package com.popeyeplay.riptide;
import org.libsdl.app.SDLActivity;
import android.os.*;
import android.content.SharedPreferences;
import android.content.pm.ActivityInfo;
import android.graphics.*;
import android.view.*;
import android.widget.RelativeLayout;
import android.util.SparseArray;
import java.io.File;

public class RiptideActivity extends SDLActivity {
    static native boolean padReady();
    static native void padAxis(int axis,int value);
    static native void padButton(int button,boolean down);
    static native long renderedFrames();
    static native void readMetrics(long[] values);
    private Controls overlay;
    private void lifecycle(String event){android.util.Log.i("RiptideLifecycle",event+" pid="+android.os.Process.myPid()+" finishing="+isFinishing()+" changingConfig="+isChangingConfigurations());}
    @Override protected String[] getLibraries(){return new String[]{"c++_shared","SDL3","RiptideControls","RiptideBootstrap"};}
    @Override protected String getMainFunction(){return "SDL_main";}
    @Override protected String[] getArguments() {
        SharedPreferences prefs = getSharedPreferences(LauncherActivity.PREF, 0);
        LauncherActivity.Preset preset = LauncherActivity.Preset.current(prefs);
        android.util.Log.i("RiptideBoot", "NativeX internal resolution " + preset.label);
        final boolean threaded = prefs.getBoolean("threaded",true);
        final boolean ordered = prefs.getBoolean("nativeOrdered",true);
        final boolean measure = getIntent().getBooleanExtra("measure_passes",false) || prefs.getBoolean("nativeMeasure",false);
        final boolean signature = prefs.getBoolean("nxSignature050",true);
        final boolean record = threaded && !measure && prefs.getBoolean("nxRecord050",false);
        final int batch = threaded && !ordered ? LauncherActivity.UPLOAD_BATCH[LauncherActivity.index(prefs,"nxUploadBatch050",5,LauncherActivity.UPLOAD_BATCH.length)] : 0;
        final int verifyAt = LauncherActivity.VERIFY_AT051[LauncherActivity.index(prefs,"nxVerifyAt051",0,LauncherActivity.VERIFY_AT051.length)];
        android.util.Log.i("RiptideBoot","[RIPTIDE051] verify frame="+verifyAt);
        android.util.Log.i("RiptideBoot","[RIPTIDE053] upload_ahead="+batch+" lean_setters="+prefs.getBoolean("nxLean050",true)+" resource_signature="+signature+" compare_unwatched="+prefs.getBoolean("nxCompare050",true)+" record_thread="+record+" dynamic_rendering="+prefs.getBoolean("nxDynamic050",true));
        return new String[] {
            getFilesDir().getAbsolutePath(), getApplicationInfo().nativeLibraryDir,
            "--game_data_root=" + LauncherActivity.folder(this).getAbsolutePath(),
            "--user_data_root=" + getFilesDir().getAbsolutePath(),
            "--gpu.driver=native", "--native_x_renderer.enabled=true", "--ui.fullscreen=true",
            "--native_x_renderer.skip_steady_passes=false",
            "--native_x_renderer.verify="+(verifyAt>0),
            "--native_x_renderer.verify_at="+verifyAt,
            "--native_x_renderer.verify_frames=2",
            "--gpu.anisotropic_override="+LauncherActivity.AF[LauncherActivity.index(prefs,"afIndex",1,LauncherActivity.AF.length)],
            "--native_x_renderer.texture_lod_bias="+LauncherActivity.index(prefs,"mipBias",0,3),
            "--native_x_renderer.memory_check_threads="+(LauncherActivity.index(prefs,"checkThreads",0,4)-1),
            "--native_x_renderer.map_guest_memory="+prefs.getBoolean("preMap",false),
            "--native_x_renderer.upload_ahead=" + batch,
            "--native_x_renderer.lean_setters=" + prefs.getBoolean("nxLean050",true),
            "--native_x_renderer.resource_signature=" + signature,
            "--native_x_renderer.compare_unwatched=" + prefs.getBoolean("nxCompare050",true),
            "--native_x_renderer.record_thread=" + record,
            "--native_x_renderer.display_queue_drain=false",
            "--native_x_renderer.dynamic_rendering=" + prefs.getBoolean("nxDynamic050",true),
            "--native_x_renderer.thread=" + prefs.getBoolean("threaded",true),
            "--native_x_renderer.precise_gate=" + prefs.getBoolean("overlap",false),
            "--native_x_renderer.unscaled_screen_fractions=" + !prefs.getBoolean("scalePost",true),
            "--native_x_renderer.gpu_passes=" + (getIntent().getBooleanExtra("measure_passes",false) || prefs.getBoolean("nativeMeasure",false)),
            "--native_x_renderer.frame_limit=" + LauncherActivity.CAPS[LauncherActivity.index(prefs,"capIndex",2,LauncherActivity.CAPS.length)],
            "--native_x_renderer.resolved_memory_mb=" + LauncherActivity.CACHE_MB[LauncherActivity.index(prefs,"resolveIndex",1,LauncherActivity.CACHE_MB.length)],
            "--native_x_renderer.display_mode=" + LauncherActivity.MODES[LauncherActivity.mode(prefs)],
            "--native_x_renderer.pipeline_storage=" + prefs.getBoolean("pipeline",true),
            "--native_x_renderer.scaling="+LauncherActivity.FILTERS[LauncherActivity.index(prefs,"nativeFilter",0,LauncherActivity.FILTERS.length)],
            "--native_x_renderer.sharpness="+LauncherActivity.SHARPNESS[LauncherActivity.index(prefs,"nativeSharp",0,LauncherActivity.SHARPNESS.length)],
            "--native_x_renderer.specialize="+(signature && prefs.getBoolean("nativeSpecialize",true)),
            "--native_x_renderer.binding_cache=" + prefs.getBoolean("bindings",true),
            "--native_x_renderer.resolution_scale=" + (preset.width / 1280.0),
            "--native_x_renderer.resolution_scale_y=" + (preset.height / 720.0),
            "--native_x_renderer.present_mode=" + (prefs.getBoolean("vsync", true) ? "vsync" : "mailbox")
        };
    }
    void immersive(){getWindow().getDecorView().setSystemUiVisibility(5894);}
    @Override public void setOrientationBis(int w,int h,boolean resize,String hint){runOnUiThread(new Runnable(){public void run(){setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);}});}
    @Override public void onCreate(Bundle b){lifecycle("onCreate:begin");setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);super.onCreate(b);immersive();if(mLayout!=null){overlay=new Controls();mLayout.addView(overlay,new RelativeLayout.LayoutParams(-1,-1));overlay.start();}lifecycle("onCreate:ready");}
    @Override protected void onStart(){super.onStart();lifecycle("onStart");}
    @Override protected void onResume(){lifecycle("onResume:begin");super.onResume();lifecycle("onResume:ready");}
    @Override public void onWindowFocusChanged(boolean f){super.onWindowFocusChanged(f);if(f)immersive();else if(overlay!=null)overlay.release();}
    @Override protected void onPause(){lifecycle("onPause:begin");if(overlay!=null)overlay.release();super.onPause();lifecycle("onPause:done");}
    @Override protected void onStop(){super.onStop();lifecycle("onStop");}
    @Override public void onTrimMemory(int level){lifecycle("onTrimMemory level="+level);super.onTrimMemory(level);}
    @Override public void onLowMemory(){lifecycle("onLowMemory");super.onLowMemory();}
    @Override protected void onDestroy(){lifecycle("onDestroy:begin");if(overlay!=null)overlay.stop();super.onDestroy();lifecycle("onDestroy:done");}
    class Controls extends View {
        final Paint paint=new Paint(3);final SparseArray<Finger> fingers=new SparseArray<>();final Handler handler=new Handler(Looper.getMainLooper());
        final SharedPreferences prefs=getSharedPreferences(LauncherActivity.PREF,0);
        final boolean details=prefs.getBoolean("metrics",false);
        final boolean touch=prefs.getBoolean("touch",true), showFps=details || prefs.getBoolean("fps",true);
        final long[] data=new long[7];
        String[] lines={};
        String timing(long us){return us>0?String.format(java.util.Locale.US,"%.1f ms",us/1000.0):"—";}
        void updateMetrics(long elapsed,long count){
            readMetrics(data);
            String battery="";
            android.content.Intent i=registerReceiver(null,new android.content.IntentFilter(android.content.Intent.ACTION_BATTERY_CHANGED));
            if(i!=null && i.hasExtra(BatteryManager.EXTRA_TEMPERATURE))
                battery="   Battery "+i.getIntExtra(BatteryManager.EXTRA_TEMPERATURE,0)/10.0+"°C";
            String rss="";
            try(java.io.BufferedReader r=new java.io.BufferedReader(new java.io.FileReader("/proc/self/status"))){
                String s;while((s=r.readLine())!=null)if(s.startsWith("VmRSS:")){
                    rss="RSS "+Long.parseLong(s.trim().split("\\s+")[1])/1024+" MiB";break;
                }
            }catch(Exception ignored){}
            lines=new String[]{data[0]+"×"+data[1]+"   "+(count>0?timing(1000*elapsed/count):"—")+"   Drawn "+data[2]+"   Undrawn "+data[3],
              "GPU "+timing(data[4])+"   Render CPU avg "+timing(data[5]),
              rss+"   Vulkan "+(data[6]>0?data[6]+" MiB":"—")+battery};
        }
        final int alpha=(int)(255*prefs.getInt("opacity",55)/100f); final float sensitivity=prefs.getInt("aim",100)/100f;
        boolean ready=false,running;long lastCount=-1,lastTime;String fps="FPS --";
        final String[] labels={"A","B","X","Y","BACK","L3","START","R3","LB","RB","↑","↓","←","→","LT","RT"};
        final int[] ids={0,1,2,3,4,7,6,8,9,10,11,12,13,14,4,5};
        final float[][] centers={{.88f,.79f},{.95f,.67f},{.81f,.67f},{.88f,.55f},{.40f,.10f},{.27f,.88f},{.60f,.10f},{.72f,.88f},{.13f,.15f},{.87f,.15f},{.19f,.43f},{.19f,.63f},{.13f,.53f},{.25f,.53f},{.05f,.15f},{.95f,.15f}};
        class Finger{int kind,index;float x,y,ox,oy;Finger(int k,int i,float x,float y){kind=k;index=i;this.x=ox=x;this.y=oy=y;}}
        Controls(){super(RiptideActivity.this);setFocusable(false);setClickable(touch);}
        long sampleStart, sampleFrames;
        final Runnable tick = new Runnable() {
            public void run() {
                if (!running) return;
                try {
                    if (touch && !ready) ready=padReady();
                    if (showFps) {
                        long n = renderedFrames(), now = SystemClock.elapsedRealtime();
                        if(n>=0 && lastCount>=0 && now>lastTime && n>=lastCount) {
                            fps = String.format(java.util.Locale.US,"RENDER FPS %.1f",(n-lastCount)*1000.0/(now-lastTime));
                            if(details)updateMetrics(now-lastTime,n-lastCount);
                            if(sampleStart == 0 || now-lastTime>2500) { sampleStart=now; sampleFrames=n; }
                            if(now-sampleStart>=5000) {
                                android.util.Log.i("RiptideFPS","drawn="+(n-sampleFrames)+" elapsed_ms="+(now-sampleStart));
                                sampleStart=now; sampleFrames=n;
                            }
                        } else fps = n<0 ? "RENDER FPS unavailable" : "RENDER FPS measuring";
                        lastCount=n; lastTime=now;
                    }
                } catch(UnsatisfiedLinkError e) {
                    android.util.Log.e("Riptide025","Native controls unavailable",e);
                    running=false;
                }
                invalidate();
                if (running) handler.postDelayed(this,1000);
            }
        };
        void start(){running=true;handler.post(tick);}void stop(){running=false;handler.removeCallbacks(tick);release();}
        float radius(int i){return getHeight()*((i==4||i==6)?.039f:((i>=10&&i<=13)?.046f:.058f));}
        boolean active(int i){for(int j=0;j<fingers.size();j++){Finger f=fingers.valueAt(j);if(f.kind==0&&f.index==i)return true;}return false;}
        void circle(Canvas c,float x,float y,float r,String s,boolean pressed){paint.setColor(pressed?0xccb67f2b:Color.argb(alpha,10,10,10));paint.setStyle(Paint.Style.FILL);c.drawCircle(x,y,r,paint);paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(Math.max(1,getHeight()*.003f));paint.setColor(Color.argb(Math.min(255,alpha+60),235,235,235));c.drawCircle(x,y,r,paint);paint.setStyle(Paint.Style.FILL);paint.setTextAlign(Paint.Align.CENTER);paint.setTextSize(r*.76f);c.drawText(s,x,y-(paint.ascent()+paint.descent())/2,paint);}
        @Override protected void onDraw(Canvas c){super.onDraw(c);float w=getWidth(),h=getHeight();if(touch){for(int i=0;i<labels.length;i++)circle(c,w*centers[i][0],h*centers[i][1],radius(i),labels[i],active(i));circle(c,w*.13f,h*.83f,h*.13f,"",false);circle(c,w*.13f,h*.83f,h*.047f,"MOVE",false);for(int j=0;j<fingers.size();j++){Finger f=fingers.valueAt(j);if(f.kind==1||f.kind==2)circle(c,f.x,f.y,h*.047f,"",true);}}paint.setStyle(Paint.Style.FILL);paint.setTextAlign(Paint.Align.LEFT);paint.setTextSize(h*.038f);paint.setColor(Color.WHITE);paint.setShadowLayer(3,1,1,Color.BLACK);if(showFps)c.drawText(fps,w*.015f,h*.055f,paint);if(details){paint.setTextSize(h*.029f);for(int j=0;j<lines.length;j++)c.drawText(lines[j],w*.015f,h*(.1f+j*.037f),paint);}if(touch&&!ready)c.drawText("Connecting controller...",w*.34f,h*.20f,paint);paint.clearShadowLayer();}
        void setButton(int i,boolean down){if(!ready)return;if(i>=14)padAxis(ids[i],down?32767:-32768);else padButton(ids[i],down);}
        void updateStick(Finger f){if(!ready)return;float r=getHeight()*(f.kind==1?.13f:.10f);float dx=(f.x-f.ox)/r,dy=(f.y-f.oy)/r;float m=(float)Math.sqrt(dx*dx+dy*dy);if(m>1){dx/=m;dy/=m;}float s=f.kind==2?sensitivity:1;int a=f.kind==1?0:2;padAxis(a,(int)(32767*Math.max(-1,Math.min(1,dx*s))));padAxis(a+1,(int)(32767*Math.max(-1,Math.min(1,dy*s))));}
        void down(int id,float x,float y){for(int i=0;i<labels.length;i++){float dx=x-centers[i][0]*getWidth(),dy=y-centers[i][1]*getHeight();if(dx*dx+dy*dy<=radius(i)*radius(i)){fingers.put(id,new Finger(0,i,x,y));setButton(i,true);return;}}int k=x<getWidth()*.45f?1:2;Finger f=new Finger(k,0,x,y);if(k==1){float cx=getWidth()*.13f,cy=getHeight()*.83f;if(Math.hypot(x-cx,y-cy)<getHeight()*.15f){f.ox=cx;f.oy=cy;}}fingers.put(id,f);updateStick(f);}
        void up(int id){Finger f=fingers.get(id);if(f==null)return;fingers.remove(id);if(f.kind==0){if(!active(f.index))setButton(f.index,false);}else if(ready){int a=f.kind==1?0:2;padAxis(a,0);padAxis(a+1,0);}}
        void release(){while(fingers.size()>0)up(fingers.keyAt(0));invalidate();}
        @Override public boolean onTouchEvent(android.view.MotionEvent e){if(!touch)return false;int a=e.getActionMasked(),i=e.getActionIndex();if(a==MotionEvent.ACTION_DOWN||a==MotionEvent.ACTION_POINTER_DOWN)down(e.getPointerId(i),e.getX(i),e.getY(i));else if(a==MotionEvent.ACTION_MOVE){for(int j=0;j<e.getPointerCount();j++){Finger f=fingers.get(e.getPointerId(j));if(f!=null&&f.kind!=0){f.x=e.getX(j);f.y=e.getY(j);updateStick(f);}}}else if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_POINTER_UP)up(e.getPointerId(i));else if(a==MotionEvent.ACTION_CANCEL)release();invalidate();return true;}
    }
}
