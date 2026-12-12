/*
 *  Copyright 2026 Diligent Graphics LLC
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 *  In no event and under no legal theory, whether in tort (including negligence),
 *  contract, or otherwise, unless required by applicable law (such as deliberate
 *  and grossly negligent acts) or agreed to in writing, shall any Contributor be
 *  liable for any damages, including any direct, indirect, special, incidental,
 *  or consequential damages of any character arising as a result of this License or
 *  out of the use or inability to use the software (including but not limited to damages
 *  for loss of goodwill, work stoppage, computer failure or malfunction, or any and
 *  all other commercial damages or losses), even if such Contributor has been advised
 *  of the possibility of such damages.
 */

#pragma once

/// \file
/// Shared DLSS utilities used by per-API DLSS backend implementations.

#include <vector>

#include <nvsdk_ngx_defs.h>
#include <nvsdk_ngx_params.h>

#include "SuperResolutionFactory.h"
#include "SuperResolutionProvider.hpp"
#include "SuperResolutionBase.hpp"

struct NVSDK_NGX_Parameter;

namespace Diligent
{

extern const char*    DLSSProjectId;
extern const wchar_t* DLSSAppDataPath;

/// Maps Diligent optimization type to NGX performance/quality preset.
NVSDK_NGX_PerfQuality_Value OptimizationTypeToNGXPerfQuality(SUPER_RESOLUTION_OPTIMIZATION_TYPE Type);

/// Computes the full set of DLSS feature flags from the description and execution attributes.
Int32 ComputeDLSSFeatureFlags(SUPER_RESOLUTION_FLAGS Flags, const ExecuteSuperResolutionAttribs& Attribs);

class DLSSProviderBase : public SuperResolutionProvider
{
public:
    /// Populates DLSS variant info using NGX capability parameters.
    virtual void EnumerateVariants(std::vector<SuperResolutionInfo>& Variants) override final;

    /// Queries DLSS optimal source settings using NGX capability parameters.
    virtual void GetSourceSettings(const SuperResolutionSourceSettingsAttribs& Attribs, SuperResolutionSourceSettings& Settings) override final;

protected:
    NVSDK_NGX_Parameter* m_pNGXParams = nullptr;
};

template <auto CreateFeature, auto ReleaseFeature>
class SuperResolutionDLSS : public SuperResolutionBase
{
public:
    SuperResolutionDLSS(IReferenceCounters*        pRefCounters,
                        const SuperResolutionDesc& Desc,
                        const SuperResolutionInfo& Info,
                        NVSDK_NGX_Parameter*       pNGXParams) :
        SuperResolutionBase{pRefCounters, Desc, Info},
        m_pNGXParams{pNGXParams}
    {
        PopulateHaltonJitterPattern(m_JitterPattern, 64);
    }

    ~SuperResolutionDLSS()
    {
        if (m_pDLSSFeature != nullptr)
            ReleaseFeature(m_pDLSSFeature);
    }

protected:
    NVSDK_NGX_Handle* AcquireFeature(const ExecuteSuperResolutionAttribs& Attribs)
    {
        const Int32 DLSSCreateFeatureFlags = ComputeDLSSFeatureFlags(m_Desc.Flags, Attribs);
        if (m_pDLSSFeature != nullptr && m_DLSSFeatureFlags == DLSSCreateFeatureFlags)
            return m_pDLSSFeature;

        if (m_pDLSSFeature != nullptr)
        {
            ReleaseFeature(m_pDLSSFeature);
            m_pDLSSFeature = nullptr;
        }
        m_DLSSFeatureFlags = DLSSCreateFeatureFlags;

        NVSDK_NGX_DLSS_Create_Params DLSSCreateParams{};
        DLSSCreateParams.Feature.InWidth        = m_Desc.InputWidth;
        DLSSCreateParams.Feature.InHeight       = m_Desc.InputHeight;
        DLSSCreateParams.Feature.InTargetWidth  = m_Desc.OutputWidth;
        DLSSCreateParams.Feature.InTargetHeight = m_Desc.OutputHeight;
        DLSSCreateParams.InFeatureCreateFlags   = DLSSCreateFeatureFlags;
        // NGX picks the model (render preset) by the quality value. At the output resolution DLSS is DLAA,
        // and 0 (MaxPerf) would select the one meant for upscaling from half the resolution; when
        // upscaling, the quality mode the input resolution was chosen for.
        if (m_Desc.InputWidth == m_Desc.OutputWidth && m_Desc.InputHeight == m_Desc.OutputHeight)
            DLSSCreateParams.Feature.InPerfQualityValue = NVSDK_NGX_PerfQuality_Value_DLAA;
        else
            DLSSCreateParams.Feature.InPerfQualityValue = OptimizationTypeToNGXPerfQuality(m_Desc.OptimizationType);
        // The model asked for, as NGX's render preset hint for every quality mode (0: NVIDIA's default for the
        // mode). The parameter object is the provider's, shared by every feature it creates: all six are set
        // each time, 0 included, so a preset given to an earlier feature does not stay.
        for (const char* PresetHint : {NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_DLAA,
                                       NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Quality,
                                       NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Balanced,
                                       NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Performance,
                                       NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_UltraPerformance,
                                       NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_UltraQuality})
            NVSDK_NGX_Parameter_SetUI(m_pNGXParams, PresetHint, m_Desc.DLSSRenderPreset);

        NVSDK_NGX_Handle* pFeature = nullptr;
        NVSDK_NGX_Result  Result   = CreateFeature(Attribs.pContext, m_pNGXParams, DLSSCreateParams, &pFeature);
        if (NVSDK_NGX_FAILED(Result))
        {
            LOG_ERROR_MESSAGE("Failed to create DLSS feature. NGX Result: ", static_cast<Uint32>(Result));
            return nullptr;
        }
        m_pDLSSFeature = pFeature;
        return m_pDLSSFeature;
    }

protected:
    NVSDK_NGX_Parameter* const m_pNGXParams;

private:
    NVSDK_NGX_Handle* m_pDLSSFeature     = nullptr;
    Int32             m_DLSSFeatureFlags = 0;
};

} // namespace Diligent
