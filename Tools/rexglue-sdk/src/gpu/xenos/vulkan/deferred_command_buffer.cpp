/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2020 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <algorithm>
#include <cstddef>
#include <rex/logging/log_category.h>
#include <chrono>
#include <cstdint>
#include <cstring>

#include <rex/assert.h>
#include <rex/platform/perf.h>
#include "gpu/xenos/vulkan/command_processor.h"
#include "gpu/xenos/vulkan/deferred_command_buffer.h"
#include <rex/math.h>

namespace rex::gpu::vulkan {

DeferredCommandBuffer::DeferredCommandBuffer(const VulkanCommandProcessor& command_processor,
                                             size_t initial_size)
    : command_processor_(command_processor) {
  command_stream_.Reserve(initial_size);
}

void DeferredCommandBuffer::Reset() {
  command_stream_.Clear();
}

void DeferredCommandBuffer::Execute(VkCommandBuffer command_buffer, VkQueryPool profiling_pool,
                                    u32 profiling_query_base,
                                    std::vector<GpuTimestampInterval>* profiling_intervals) {
#ifdef REXGLUE_ENABLE_PERF_COUNTERS
  const auto execute_started_at = std::chrono::steady_clock::now();
#endif
#if REXGPU_FINE_GRAINED_DRAW_SCOPES
  REX_PROFILE_SCOPE("gpu");
#endif  // REXGPU_FINE_GRAINED_DRAW_SCOPES

  const gpu::vulkan::VulkanDevice::Functions& dfn =
      command_processor_.GetVulkanDevice()->GetFunctions();
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
  // Only diagnostic builds emit these queries. Each interval owns two adjacent queries.
  auto begin_interval = [&]() -> u32 {
    if (profiling_pool == VK_NULL_HANDLE || !profiling_intervals ||
        profiling_intervals->size() >= 511) {
      return UINT32_MAX;
    }
    const u32 first = profiling_query_base + 2 +
                      static_cast<u32>(profiling_intervals->size()) * 2;
    dfn.vkCmdWriteTimestamp(command_buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                            profiling_pool, first);
    return first;
  };
  auto end_interval = [&](u32 first, u32 kind, u32 width, u32 height, u32 draws) {
    if (first == UINT32_MAX) return;
    dfn.vkCmdWriteTimestamp(command_buffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                            profiling_pool, first + 1);
    profiling_intervals->push_back({first - profiling_query_base, kind, width, height, draws});
  };
  u32 renderpass_interval = UINT32_MAX;
  u32 renderpass_width = 0, renderpass_height = 0, renderpass_draws = 0;
#else
  (void)profiling_pool;
  (void)profiling_query_base;
  (void)profiling_intervals;
#endif
  // RIPTIDE043: inspect only a marked classic host pass. Do not change
  // guest coordinates, image dimensions, scissor commands or draw count.
  const bool tight_enabled = command_processor_.GetVulkanSettings().tight_render_area.Get();
  VkRect2D last_scissor{};
  bool scissor_known = false;
  bool marked_pass = false;
  auto tight_area = [&](const ArgsVkBeginRenderPass& begin,
                        const uintmax_t* cursor, size_t remaining) -> VkRect2D {
    const VkRect2D full = begin.render_area;
    if (!tight_enabled || !begin.allow_tight_area || begin.clear_value_count ||
        begin.contents != VK_SUBPASS_CONTENTS_INLINE || full.offset.x || full.offset.y) {
      return full;
    }
    VkRect2D scissor = last_scissor;
    bool known = scissor_known;
    u64 right = 0, bottom = 0;
    auto include_rect = [&](const VkRect2D& rect) -> bool {
      if (rect.offset.x < 0 || rect.offset.y < 0) return false;
      if (!rect.extent.width || !rect.extent.height) return true;
      const u64 x = static_cast<u64>(rect.offset.x);
      const u64 y = static_cast<u64>(rect.offset.y);
      if (x >= full.extent.width || y >= full.extent.height) return false;
      right = std::max(right, std::min<u64>(full.extent.width, x + rect.extent.width));
      bottom = std::max(bottom, std::min<u64>(full.extent.height, y + rect.extent.height));
      return true;
    };
    while (remaining >= kCommandHeaderSizeElements) {
      const auto& h = *reinterpret_cast<const CommandHeader*>(cursor);
      cursor += kCommandHeaderSizeElements;
      remaining -= kCommandHeaderSizeElements;
      if (h.arguments_size_elements > remaining) return full;
      switch (h.command) {
        case Command::kVkSetScissor: {
          const auto& a = *reinterpret_cast<const ArgsVkSetScissor*>(cursor);
          known = a.first_scissor == 0 && a.scissor_count == 1;
          if (known) scissor = *reinterpret_cast<const VkRect2D*>(
              reinterpret_cast<const u8*>(cursor) +
              rex::RoundUpPow2(sizeof(ArgsVkSetScissor), alignof(VkRect2D)));
        } break;
        case Command::kVkDraw:
        case Command::kVkDrawIndexed:
          if (!known || !include_rect(scissor)) return full;
          break;
        case Command::kVkClearAttachments: {
          const auto& a = *reinterpret_cast<const ArgsVkClearAttachments*>(cursor);
          const size_t offset = rex::RoundUpPow2(
              rex::RoundUpPow2(sizeof(ArgsVkClearAttachments), alignof(VkClearAttachment)) +
              sizeof(VkClearAttachment) * a.attachment_count, alignof(VkClearRect));
          const auto* rects = reinterpret_cast<const VkClearRect*>(
              reinterpret_cast<const u8*>(cursor) + offset);
          for (u32 i = 0; i < a.rect_count; ++i) {
            if (!include_rect(rects[i].rect)) return full;
          }
        } break;
        case Command::kVkEndRenderPass: {
          if (!right || !bottom) return full;
          // Round outwards to a conservative 64-pixel tile multiple. Keep origin 0.
          VkRect2D result = full;
          result.extent.width = static_cast<u32>(std::min<u64>(full.extent.width, (right + 63) & ~u64(63)));
          result.extent.height = static_cast<u32>(std::min<u64>(full.extent.height, (bottom + 63) & ~u64(63)));
          return result;
        }
        case Command::kVkBindDescriptorSets:
        case Command::kVkBindIndexBuffer:
        case Command::kVkBindPipeline:
        case Command::kVkBindVertexBuffers:
        case Command::kVkPushConstants:
        case Command::kVkSetBlendConstants:
        case Command::kVkSetDepthBias:
        case Command::kVkSetStencilCompareMask:
        case Command::kVkSetStencilReference:
        case Command::kVkSetStencilWriteMask:
        case Command::kVkSetViewport:
        case Command::kVkBeginQuery:
        case Command::kVkEndQuery:
        case Command::kVkWriteTimestamp:
          break;
        default: return full;
      }
      cursor += h.arguments_size_elements;
      remaining -= h.arguments_size_elements;
    }
    return full;
  };
  u64 eligible_passes = 0, tightened_passes = 0, full_pixels = 0, used_pixels = 0;
  const uintmax_t* stream = command_stream_.Data();
  size_t stream_remaining = command_stream_.Size();
  while (stream_remaining) {
    const CommandHeader& header = *reinterpret_cast<const CommandHeader*>(stream);
    stream += kCommandHeaderSizeElements;
    stream_remaining -= kCommandHeaderSizeElements;

    switch (header.command) {
      case Command::kVkBeginRenderPass: {
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        renderpass_interval = begin_interval();
#endif
        REX_PERF_INC("vk_renderpass_count");
        auto& args = *reinterpret_cast<const ArgsVkBeginRenderPass*>(stream);
        size_t offset_bytes = sizeof(ArgsVkBeginRenderPass);
        VkRenderPassBeginInfo render_pass_begin_info;
        render_pass_begin_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        render_pass_begin_info.pNext = nullptr;
        render_pass_begin_info.renderPass = args.render_pass;
        render_pass_begin_info.framebuffer = args.framebuffer;
        marked_pass = args.allow_tight_area;
        if (!marked_pass) scissor_known = false;
        render_pass_begin_info.renderArea = tight_area(
            args, stream + header.arguments_size_elements,
            stream_remaining - header.arguments_size_elements);
        if (tight_enabled && marked_pass) {
          ++eligible_passes;
          const auto& actual = render_pass_begin_info.renderArea.extent;
          full_pixels += u64(args.render_area.extent.width) * args.render_area.extent.height;
          used_pixels += u64(actual.width) * actual.height;
          if (actual.width != args.render_area.extent.width || actual.height != args.render_area.extent.height) {
            ++tightened_passes;
          }
        }
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        renderpass_width = render_pass_begin_info.renderArea.extent.width;
        renderpass_height = render_pass_begin_info.renderArea.extent.height;
        renderpass_draws = 0;
#endif
        render_pass_begin_info.clearValueCount = args.clear_value_count;
        if (render_pass_begin_info.clearValueCount) {
          offset_bytes = rex::RoundUpPow2(offset_bytes, alignof(VkClearValue));
          render_pass_begin_info.pClearValues = reinterpret_cast<const VkClearValue*>(
              reinterpret_cast<const u8*>(stream) + offset_bytes);
          offset_bytes += sizeof(VkClearValue) * render_pass_begin_info.clearValueCount;
        } else {
          render_pass_begin_info.pClearValues = nullptr;
        }
        dfn.vkCmdBeginRenderPass(command_buffer, &render_pass_begin_info, args.contents);
      } break;

      case Command::kVkBeginQuery: {
        auto& args = *reinterpret_cast<const ArgsVkBeginQuery*>(stream);
        dfn.vkCmdBeginQuery(command_buffer, args.query_pool, args.query, args.flags);
      } break;

      case Command::kVkBindDescriptorSets: {
        auto& args = *reinterpret_cast<const ArgsVkBindDescriptorSets*>(stream);
        size_t offset_bytes =
            rex::RoundUpPow2(sizeof(ArgsVkBindDescriptorSets), alignof(VkDescriptorSet));
        const VkDescriptorSet* descriptor_sets = reinterpret_cast<const VkDescriptorSet*>(
            reinterpret_cast<const u8*>(stream) + offset_bytes);
        offset_bytes += sizeof(VkDescriptorSet) * args.descriptor_set_count;
        const u32* dynamic_offsets = nullptr;
        if (args.dynamic_offset_count) {
          offset_bytes = rex::RoundUpPow2(offset_bytes, alignof(u32));
          dynamic_offsets =
              reinterpret_cast<const u32*>(reinterpret_cast<const u8*>(stream) + offset_bytes);
          offset_bytes += sizeof(u32) * args.dynamic_offset_count;
        }
        dfn.vkCmdBindDescriptorSets(command_buffer, args.pipeline_bind_point, args.layout,
                                    args.first_set, args.descriptor_set_count, descriptor_sets,
                                    args.dynamic_offset_count, dynamic_offsets);
      } break;

      case Command::kVkBindIndexBuffer: {
        auto& args = *reinterpret_cast<const ArgsVkBindIndexBuffer*>(stream);
        dfn.vkCmdBindIndexBuffer(command_buffer, args.buffer, args.offset, args.index_type);
      } break;

      case Command::kVkBindPipeline: {
        auto& args = *reinterpret_cast<const ArgsVkBindPipeline*>(stream);
        dfn.vkCmdBindPipeline(command_buffer, args.pipeline_bind_point, args.pipeline);
      } break;

      case Command::kVkBindVertexBuffers: {
        auto& args = *reinterpret_cast<const ArgsVkBindVertexBuffers*>(stream);
        size_t offset_bytes = rex::RoundUpPow2(sizeof(ArgsVkBindVertexBuffers), alignof(VkBuffer));
        const VkBuffer* buffers =
            reinterpret_cast<const VkBuffer*>(reinterpret_cast<const u8*>(stream) + offset_bytes);
        offset_bytes = rex::RoundUpPow2(offset_bytes + sizeof(VkBuffer) * args.binding_count,
                                        alignof(VkDeviceSize));
        const VkDeviceSize* offsets = reinterpret_cast<const VkDeviceSize*>(
            reinterpret_cast<const u8*>(stream) + offset_bytes);
        dfn.vkCmdBindVertexBuffers(command_buffer, args.first_binding, args.binding_count, buffers,
                                   offsets);
      } break;

      case Command::kVkClearAttachments: {
        auto& args = *reinterpret_cast<const ArgsVkClearAttachments*>(stream);
        size_t offset_bytes =
            rex::RoundUpPow2(sizeof(ArgsVkClearAttachments), alignof(VkClearAttachment));
        const VkClearAttachment* attachments = reinterpret_cast<const VkClearAttachment*>(
            reinterpret_cast<const u8*>(stream) + offset_bytes);
        offset_bytes = rex::RoundUpPow2(
            offset_bytes + sizeof(VkClearAttachment) * args.attachment_count, alignof(VkClearRect));
        const VkClearRect* rects = reinterpret_cast<const VkClearRect*>(
            reinterpret_cast<const u8*>(stream) + offset_bytes);
        dfn.vkCmdClearAttachments(command_buffer, args.attachment_count, attachments,
                                  args.rect_count, rects);
      } break;

      case Command::kVkClearColorImage: {
        auto& args = *reinterpret_cast<const ArgsVkClearColorImage*>(stream);
        dfn.vkCmdClearColorImage(
            command_buffer, args.image, args.image_layout, &args.color, args.range_count,
            reinterpret_cast<const VkImageSubresourceRange*>(
                reinterpret_cast<const u8*>(stream) +
                rex::RoundUpPow2(sizeof(ArgsVkClearColorImage), alignof(VkImageSubresourceRange))));
      } break;

      case Command::kVkCopyBuffer: {
        REX_PERF_INC("vk_copy_buffer_count");
        auto& args = *reinterpret_cast<const ArgsVkCopyBuffer*>(stream);
        dfn.vkCmdCopyBuffer(command_buffer, args.src_buffer, args.dst_buffer, args.region_count,
                            reinterpret_cast<const VkBufferCopy*>(
                                reinterpret_cast<const u8*>(stream) +
                                rex::RoundUpPow2(sizeof(ArgsVkCopyBuffer), alignof(VkBufferCopy))));
      } break;

      case Command::kVkCopyBufferToImage: {
        REX_PERF_INC("vk_copy_image_count");
        auto& args = *reinterpret_cast<const ArgsVkCopyBufferToImage*>(stream);
        dfn.vkCmdCopyBufferToImage(
            command_buffer, args.src_buffer, args.dst_image, args.dst_image_layout,
            args.region_count,
            reinterpret_cast<const VkBufferImageCopy*>(
                reinterpret_cast<const u8*>(stream) +
                rex::RoundUpPow2(sizeof(ArgsVkCopyBufferToImage), alignof(VkBufferImageCopy))));
      } break;

      case Command::kVkCopyQueryPoolResults: {
        auto& args = *reinterpret_cast<const ArgsVkCopyQueryPoolResults*>(stream);
        dfn.vkCmdCopyQueryPoolResults(command_buffer, args.query_pool, args.first_query,
                                      args.query_count, args.dst_buffer, args.dst_offset,
                                      args.stride, args.flags);
      } break;

      case Command::kVkDispatch: {
        auto& args = *reinterpret_cast<const ArgsVkDispatch*>(stream);
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        const u32 dispatch_interval = begin_interval();
#endif
        REX_PERF_INC("vk_dispatch_count");
        REX_PERF_ADD("vk_dispatch_workgroups", static_cast<u64>(args.group_count_x) *
                                                   args.group_count_y * args.group_count_z);
        dfn.vkCmdDispatch(command_buffer, args.group_count_x, args.group_count_y,
                          args.group_count_z);
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        end_interval(dispatch_interval, 1, args.group_count_x,
                     args.group_count_y, args.group_count_z);
#endif
      } break;

      case Command::kVkDraw: {
        auto& args = *reinterpret_cast<const ArgsVkDraw*>(stream);
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        ++renderpass_draws;
#endif
        REX_PERF_INC("vk_draw_count");
        REX_PERF_ADD("vk_draw_vertices", static_cast<u64>(args.vertex_count) *
                                              args.instance_count);
        dfn.vkCmdDraw(command_buffer, args.vertex_count, args.instance_count, args.first_vertex,
                      args.first_instance);
      } break;

      case Command::kVkDrawIndexed: {
        auto& args = *reinterpret_cast<const ArgsVkDrawIndexed*>(stream);
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        ++renderpass_draws;
#endif
        REX_PERF_INC("vk_draw_count");
        REX_PERF_ADD("vk_draw_vertices", static_cast<u64>(args.index_count) *
                                              args.instance_count);
        dfn.vkCmdDrawIndexed(command_buffer, args.index_count, args.instance_count,
                             args.first_index, args.vertex_offset, args.first_instance);
      } break;

      case Command::kVkEndQuery: {
        auto& args = *reinterpret_cast<const ArgsVkEndQuery*>(stream);
        dfn.vkCmdEndQuery(command_buffer, args.query_pool, args.query);
      } break;

      case Command::kVkEndRenderPass:
        if (!marked_pass) scissor_known = false;
        marked_pass = false;
        dfn.vkCmdEndRenderPass(command_buffer);
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        end_interval(renderpass_interval, 0, renderpass_width, renderpass_height,
                     renderpass_draws);
        renderpass_interval = UINT32_MAX;
#endif
        break;

      case Command::kVkBeginRendering: {
        scissor_known = false;
        marked_pass = false;
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        renderpass_interval = begin_interval();
#endif
        auto& args = *reinterpret_cast<const ArgsVkBeginRendering*>(stream);
        size_t offset_bytes =
            rex::RoundUpPow2(sizeof(ArgsVkBeginRendering), alignof(VkRenderingAttachmentInfo));
        const VkRenderingAttachmentInfo* color_attachments =
            args.color_attachment_count ? reinterpret_cast<const VkRenderingAttachmentInfo*>(
                                              reinterpret_cast<const u8*>(stream) + offset_bytes)
                                        : nullptr;
        offset_bytes += sizeof(VkRenderingAttachmentInfo) * args.color_attachment_count;
        const VkRenderingAttachmentInfo* depth_attachment =
            args.has_depth_attachment ? reinterpret_cast<const VkRenderingAttachmentInfo*>(
                                            reinterpret_cast<const u8*>(stream) + offset_bytes)
                                      : nullptr;
        if (args.has_depth_attachment) {
          offset_bytes += sizeof(VkRenderingAttachmentInfo);
        }
        const VkRenderingAttachmentInfo* stencil_attachment =
            args.has_stencil_attachment ? reinterpret_cast<const VkRenderingAttachmentInfo*>(
                                              reinterpret_cast<const u8*>(stream) + offset_bytes)
                                        : nullptr;
        VkRenderingInfo rendering_info = {};
        rendering_info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        rendering_info.flags = args.flags;
        rendering_info.renderArea = args.render_area;
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        renderpass_width = args.render_area.extent.width;
        renderpass_height = args.render_area.extent.height;
        renderpass_draws = 0;
#endif
        rendering_info.layerCount = args.layer_count;
        rendering_info.viewMask = args.view_mask;
        rendering_info.colorAttachmentCount = args.color_attachment_count;
        rendering_info.pColorAttachments = color_attachments;
        rendering_info.pDepthAttachment = depth_attachment;
        rendering_info.pStencilAttachment = stencil_attachment;
        dfn.vkCmdBeginRendering(command_buffer, &rendering_info);
      } break;

      case Command::kVkEndRendering:
        scissor_known = false;
        dfn.vkCmdEndRendering(command_buffer);
#if defined(REXGLUE_ENABLE_PERF_COUNTERS) || defined(__ANDROID__)
        end_interval(renderpass_interval, 0, renderpass_width, renderpass_height,
                     renderpass_draws);
        renderpass_interval = UINT32_MAX;
#endif
        break;

      case Command::kVkPipelineBarrier: {
        auto& args = *reinterpret_cast<const ArgsVkPipelineBarrier*>(stream);
        REX_PERF_INC("vk_barrier_count");
        REX_PERF_ADD("vk_barrier_images", args.image_memory_barrier_count);
        size_t barrier_offset_bytes = sizeof(ArgsVkPipelineBarrier);
        const VkMemoryBarrier* memory_barriers = nullptr;
        if (args.memory_barrier_count) {
          barrier_offset_bytes = rex::RoundUpPow2(barrier_offset_bytes, alignof(VkMemoryBarrier));
          memory_barriers = reinterpret_cast<const VkMemoryBarrier*>(
              reinterpret_cast<const u8*>(stream) + barrier_offset_bytes);
          barrier_offset_bytes += sizeof(VkMemoryBarrier) * args.memory_barrier_count;
        }
        const VkBufferMemoryBarrier* buffer_memory_barriers = nullptr;
        if (args.buffer_memory_barrier_count) {
          barrier_offset_bytes =
              rex::RoundUpPow2(barrier_offset_bytes, alignof(VkBufferMemoryBarrier));
          buffer_memory_barriers = reinterpret_cast<const VkBufferMemoryBarrier*>(
              reinterpret_cast<const u8*>(stream) + barrier_offset_bytes);
          barrier_offset_bytes += sizeof(VkBufferMemoryBarrier) * args.buffer_memory_barrier_count;
        }
        const VkImageMemoryBarrier* image_memory_barriers = nullptr;
        if (args.image_memory_barrier_count) {
          barrier_offset_bytes =
              rex::RoundUpPow2(barrier_offset_bytes, alignof(VkImageMemoryBarrier));
          image_memory_barriers = reinterpret_cast<const VkImageMemoryBarrier*>(
              reinterpret_cast<const u8*>(stream) + barrier_offset_bytes);
          barrier_offset_bytes += sizeof(VkImageMemoryBarrier) * args.image_memory_barrier_count;
        }
        dfn.vkCmdPipelineBarrier(command_buffer, args.src_stage_mask, args.dst_stage_mask,
                                 args.dependency_flags, args.memory_barrier_count, memory_barriers,
                                 args.buffer_memory_barrier_count, buffer_memory_barriers,
                                 args.image_memory_barrier_count, image_memory_barriers);
      } break;

      case Command::kVkPushConstants: {
        auto& args = *reinterpret_cast<const ArgsVkPushConstants*>(stream);
        dfn.vkCmdPushConstants(command_buffer, args.layout, args.stage_flags, args.offset,
                               args.size,
                               reinterpret_cast<const u8*>(stream) + sizeof(ArgsVkPushConstants));
      } break;

      case Command::kVkResetQueryPool: {
        auto& args = *reinterpret_cast<const ArgsVkResetQueryPool*>(stream);
        dfn.vkCmdResetQueryPool(command_buffer, args.query_pool, args.first_query,
                                args.query_count);
      } break;

      case Command::kVkWriteTimestamp: {
        auto& args = *reinterpret_cast<const ArgsVkWriteTimestamp*>(stream);
        dfn.vkCmdWriteTimestamp(command_buffer, args.pipeline_stage, args.query_pool, args.query);
      } break;

      case Command::kVkSetBlendConstants: {
        auto& args = *reinterpret_cast<const ArgsVkSetBlendConstants*>(stream);
        dfn.vkCmdSetBlendConstants(command_buffer, args.blend_constants);
      } break;

      case Command::kVkSetDepthBias: {
        auto& args = *reinterpret_cast<const ArgsVkSetDepthBias*>(stream);
        dfn.vkCmdSetDepthBias(command_buffer, args.depth_bias_constant_factor,
                              args.depth_bias_clamp, args.depth_bias_slope_factor);
      } break;

      case Command::kVkSetScissor: {
        auto& args = *reinterpret_cast<const ArgsVkSetScissor*>(stream);
        const auto* scissors = reinterpret_cast<const VkRect2D*>(
            reinterpret_cast<const u8*>(stream) +
            rex::RoundUpPow2(sizeof(ArgsVkSetScissor), alignof(VkRect2D)));
        scissor_known = args.first_scissor == 0 && args.scissor_count == 1;
        if (scissor_known) last_scissor = scissors[0];
        dfn.vkCmdSetScissor(command_buffer, args.first_scissor, args.scissor_count, scissors);
      } break;

      case Command::kVkSetStencilCompareMask: {
        auto& args = *reinterpret_cast<const ArgsVkSetStencilMaskReference*>(stream);
        dfn.vkCmdSetStencilCompareMask(command_buffer, args.face_mask, args.mask_reference);
      } break;

      case Command::kVkSetStencilReference: {
        auto& args = *reinterpret_cast<const ArgsVkSetStencilMaskReference*>(stream);
        dfn.vkCmdSetStencilReference(command_buffer, args.face_mask, args.mask_reference);
      } break;

      case Command::kVkSetStencilWriteMask: {
        auto& args = *reinterpret_cast<const ArgsVkSetStencilMaskReference*>(stream);
        dfn.vkCmdSetStencilWriteMask(command_buffer, args.face_mask, args.mask_reference);
      } break;

      case Command::kVkSetViewport: {
        auto& args = *reinterpret_cast<const ArgsVkSetViewport*>(stream);
        dfn.vkCmdSetViewport(command_buffer, args.first_viewport, args.viewport_count,
                             reinterpret_cast<const VkViewport*>(
                                 reinterpret_cast<const u8*>(stream) +
                                 rex::RoundUpPow2(sizeof(ArgsVkSetViewport), alignof(VkViewport))));
      } break;

      default:
        REX_UNHANDLED_CASE(header.command);
        break;
    }

    stream += header.arguments_size_elements;
    stream_remaining -= header.arguments_size_elements;
  }
  if (tight_enabled && eligible_passes) {
    static u64 submissions = 0;
    static u64 total_passes = 0, total_tight = 0, total_full = 0, total_used = 0;
    total_passes += eligible_passes; total_tight += tightened_passes;
    total_full += full_pixels; total_used += used_pixels;
    if (++submissions == 1 || submissions % 60 == 0) {
      REXGPU_INFO("[RIPTIDE043] render-area cumulative: {}/{} tightened, {} / {} pixels",
                  total_tight, total_passes, total_used, total_full);
    }
  }
#ifdef REXGLUE_ENABLE_PERF_COUNTERS
  REX_PERF_ADD("deferred_execute_us",
               std::chrono::duration_cast<std::chrono::microseconds>(
                   std::chrono::steady_clock::now() - execute_started_at).count());
#endif
}

void DeferredCommandBuffer::CmdVkPipelineBarrier(
    VkPipelineStageFlags src_stage_mask, VkPipelineStageFlags dst_stage_mask,
    VkDependencyFlags dependency_flags, u32 memory_barrier_count,
    const VkMemoryBarrier* memory_barriers, u32 buffer_memory_barrier_count,
    const VkBufferMemoryBarrier* buffer_memory_barriers, u32 image_memory_barrier_count,
    const VkImageMemoryBarrier* image_memory_barriers) {
  size_t arguments_size = sizeof(ArgsVkPipelineBarrier);
  size_t memory_barriers_offset = 0;
  if (memory_barrier_count) {
    arguments_size = rex::RoundUpPow2(arguments_size, alignof(VkMemoryBarrier));
    memory_barriers_offset = arguments_size;
    arguments_size += sizeof(VkMemoryBarrier) * memory_barrier_count;
  }
  size_t buffer_memory_barriers_offset = 0;
  if (buffer_memory_barrier_count) {
    arguments_size = rex::RoundUpPow2(arguments_size, alignof(VkBufferMemoryBarrier));
    buffer_memory_barriers_offset = arguments_size;
    arguments_size += sizeof(VkBufferMemoryBarrier) * buffer_memory_barrier_count;
  }
  size_t image_memory_barriers_offset = 0;
  if (image_memory_barrier_count) {
    arguments_size = rex::RoundUpPow2(arguments_size, alignof(VkImageMemoryBarrier));
    image_memory_barriers_offset = arguments_size;
    arguments_size += sizeof(VkImageMemoryBarrier) * image_memory_barrier_count;
  }
  u8* args_ptr = reinterpret_cast<u8*>(WriteCommand(Command::kVkPipelineBarrier, arguments_size));
  auto& args = *reinterpret_cast<ArgsVkPipelineBarrier*>(args_ptr);
  args.src_stage_mask = src_stage_mask;
  args.dst_stage_mask = dst_stage_mask;
  args.dependency_flags = dependency_flags;
  args.memory_barrier_count = memory_barrier_count;
  args.buffer_memory_barrier_count = buffer_memory_barrier_count;
  args.image_memory_barrier_count = image_memory_barrier_count;
  if (memory_barrier_count) {
    std::memcpy(args_ptr + memory_barriers_offset, memory_barriers,
                sizeof(VkMemoryBarrier) * memory_barrier_count);
  }
  if (buffer_memory_barrier_count) {
    std::memcpy(args_ptr + buffer_memory_barriers_offset, buffer_memory_barriers,
                sizeof(VkBufferMemoryBarrier) * buffer_memory_barrier_count);
  }
  if (image_memory_barrier_count) {
    std::memcpy(args_ptr + image_memory_barriers_offset, image_memory_barriers,
                sizeof(VkImageMemoryBarrier) * image_memory_barrier_count);
  }
}

void DeferredCommandBuffer::CmdVkBeginRendering(const VkRenderingInfo* rendering_info) {
  REX_ASSERT(rendering_info->pNext == nullptr);

  size_t arguments_size =
      rex::RoundUpPow2(sizeof(ArgsVkBeginRendering), alignof(VkRenderingAttachmentInfo));
  size_t color_attachments_offset = arguments_size;
  arguments_size += sizeof(VkRenderingAttachmentInfo) * rendering_info->colorAttachmentCount;
  size_t depth_attachment_offset = arguments_size;
  if (rendering_info->pDepthAttachment) {
    arguments_size += sizeof(VkRenderingAttachmentInfo);
  }
  size_t stencil_attachment_offset = arguments_size;
  if (rendering_info->pStencilAttachment) {
    arguments_size += sizeof(VkRenderingAttachmentInfo);
  }

  u8* args_ptr = reinterpret_cast<u8*>(WriteCommand(Command::kVkBeginRendering, arguments_size));
  auto& args = *reinterpret_cast<ArgsVkBeginRendering*>(args_ptr);
  args.flags = rendering_info->flags;
  args.render_area = rendering_info->renderArea;
  args.layer_count = rendering_info->layerCount;
  args.view_mask = rendering_info->viewMask;
  args.color_attachment_count = rendering_info->colorAttachmentCount;
  args.has_depth_attachment = rendering_info->pDepthAttachment != nullptr;
  args.has_stencil_attachment = rendering_info->pStencilAttachment != nullptr;

  if (rendering_info->colorAttachmentCount) {
    std::memcpy(args_ptr + color_attachments_offset, rendering_info->pColorAttachments,
                sizeof(VkRenderingAttachmentInfo) * rendering_info->colorAttachmentCount);
  }
  if (rendering_info->pDepthAttachment) {
    std::memcpy(args_ptr + depth_attachment_offset, rendering_info->pDepthAttachment,
                sizeof(VkRenderingAttachmentInfo));
  }
  if (rendering_info->pStencilAttachment) {
    std::memcpy(args_ptr + stencil_attachment_offset, rendering_info->pStencilAttachment,
                sizeof(VkRenderingAttachmentInfo));
  }
}

void* DeferredCommandBuffer::WriteCommand(Command command, size_t arguments_size_bytes) {
  return command_stream_.Write(command, arguments_size_bytes);
}

}  // namespace rex::gpu::vulkan
