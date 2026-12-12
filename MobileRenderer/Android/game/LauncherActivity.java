package com.popeyeplay.riptide;
import android.app.*;
import android.os.Bundle;
import android.content.*;
import android.content.pm.ActivityInfo;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.graphics.Color;
import android.graphics.drawable.Drawable;
import android.view.*;
import android.widget.*;
import java.io.File;
import java.io.InputStream;

public class LauncherActivity extends Activity {
    static final String PREF="riptide025";
    private static final String PRESET_KEY = "native_render_size";
    enum Preset {
        MINIMUM("Minimum",256,144), ULTRA_LOW("Ultra Low", 320, 180),
        VERY_LOW("Very Low", 480, 270),
        LOW("Low", 640, 360),
        MEDIUM("Medium", 960, 540),
        HIGH("High", 1280, 720);

        final int width, height;
        final String label;
        Preset(String name, int width, int height) {
            this.width = width;
            this.height = height;
            label = name + "  " + width + "×" + height;
        }
        static Preset current(SharedPreferences prefs) {
            String saved = prefs.getString(PRESET_KEY, ULTRA_LOW.name());
            for (Preset preset : values()) if (preset.name().equals(saved)) return preset;
            return ULTRA_LOW;
        }
    }
    static File defaultFolder(Context c) {return new File(c.getExternalFilesDir(null),"GameFiles");}
    static File folder(Context c) {return new File(c.getSharedPreferences(PREF,0).getString("folder",defaultFolder(c).getAbsolutePath()));}
    static File named(File dir,String name) {
        File[] list=dir.listFiles(); if(list!=null) for(File f:list) if(f.getName().equalsIgnoreCase(name)) return f;
        return new File(dir,name);
    }
    static boolean valid(File f) {return named(f,"default.xex").isFile() && named(named(f,"di"),"Data0.pak").isFile();}
    SharedPreferences prefs; LinearLayout panel, settings, management; TextView status, rendererStatus; ImageButton play;
    static final int[] VERIFY_AT051={0,120,600,1200,1800,2400,4200,6000};
    static final String[] FILTERS={"bilinear","fsr","nis"};
    static final double[] SHARPNESS={-1.0,0.0,0.25,0.5};
    int dp(float n){return (int)(n*getResources().getDisplayMetrics().density+.5f);}
    TextView text(String s,int size){TextView v=new TextView(this);v.setText(s);v.setTextColor(0xffffe4bd);v.setTextSize(size);return v;}
    Drawable art(String name){try(InputStream in=getAssets().open(name+".png")){return Drawable.createFromStream(in,null);}catch(Exception e){android.util.Log.e("Riptide025","Missing art "+name,e);return null;}}
    ImageButton imageButton(LinearLayout parent,String asset,String description,final Runnable action){
        ImageButton b=new ImageButton(this);b.setBackgroundColor(Color.TRANSPARENT);b.setImageDrawable(art(asset));b.setScaleType(ImageView.ScaleType.FIT_CENTER);b.setPadding(0,0,0,0);b.setContentDescription(description);
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,dp(86));p.setMargins(0,dp(4),0,dp(4));parent.addView(b,p);
        b.setOnClickListener(new View.OnClickListener(){public void onClick(View v){action.run();}});return b;
    }
    void textButton(LinearLayout parent,String label,final Runnable action){TextView t=text(label,14);t.setGravity(Gravity.CENTER);t.setBackground(art("settings_row"));t.setPadding(dp(55),dp(10),dp(10),dp(10));parent.addView(t,new LinearLayout.LayoutParams(-1,dp(60)));t.setOnClickListener(new View.OnClickListener(){public void onClick(View v){action.run();}});}
    LinearLayout row(String icon){LinearLayout r=new LinearLayout(this);r.setOrientation(0);r.setGravity(Gravity.CENTER_VERTICAL);r.setBackground(art("settings_row"));r.setPadding(dp(10),dp(5),dp(15),dp(5));LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,dp(66));p.setMargins(0,dp(3),0,dp(3));settings.addView(r,p);ImageView i=new ImageView(this);i.setImageDrawable(art(icon));i.setScaleType(ImageView.ScaleType.FIT_CENTER);r.addView(i,new LinearLayout.LayoutParams(dp(46),dp(46)));return r;}
    void check(String label,String icon,final String key,boolean def){LinearLayout r=row(icon);CheckBox c=new CheckBox(this);c.setText(label);c.setTextSize(13);c.setTextColor(0xffffe4bd);c.setChecked(prefs.getBoolean(key,def));r.addView(c,new LinearLayout.LayoutParams(0,-2,1));c.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener(){public void onCheckedChanged(CompoundButton v,boolean b){prefs.edit().putBoolean(key,b).apply();}});}
    void slider(final String label,final String key,int def,final int min,int max){final TextView t=text(label+": "+prefs.getInt(key,def),14);settings.addView(t);SeekBar b=new SeekBar(this);b.setMax(max-min);b.setProgress(prefs.getInt(key,def)-min);settings.addView(b);b.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){public void onStartTrackingTouch(SeekBar x){}public void onStopTrackingTouch(SeekBar x){}public void onProgressChanged(SeekBar x,int value,boolean user){prefs.edit().putInt(key,value+min).apply();t.setText(label+": "+(value+min));}});}
    boolean available(){return !prefs.getBoolean("detached",false)&&valid(folder(this));}
    void refresh(){File f=folder(this);boolean ok=available();status.setText(ok?"GAME FILES FOUND\n"+f.getAbsolutePath():"GAME FILES REQUIRED\nLocate the Xbox 360 GameFiles folder.");status.setTextColor(0xffffe4bd);play.setEnabled(ok);play.setAlpha(ok?1f:.45f);}
    void pick(){Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);try{startActivityForResult(i,25);}catch(Exception e){manual();}}
    void manual(){final EditText e=new EditText(this);e.setSingleLine(false);e.setText(folder(this).getAbsolutePath());new AlertDialog.Builder(this).setTitle("Readable Xbox 360 game folder").setMessage("Select the folder containing default.xex and di/Data0.pak. Android storage access restrictions still apply.").setView(e).setPositiveButton("Use folder",new DialogInterface.OnClickListener(){public void onClick(DialogInterface d,int w){save(new File(e.getText().toString().trim()));}}).setNegativeButton("Cancel",null).show();}
    void save(File f){if(!valid(f)){new AlertDialog.Builder(this).setTitle("Folder unavailable").setMessage("The native engine needs readable local default.xex and di/Data0.pak. Use the existing app-specific GameFiles folder, or a readable local directory. A document-provider URI alone is not a native path.").setPositiveButton("OK",null).show();return;}prefs.edit().putString("folder",f.getAbsolutePath()).remove("detached").apply();refresh();}
    void unlink(){new AlertDialog.Builder(this).setTitle("Remove game files from launcher?").setMessage("This forgets the selected folder only. Your original game files will NOT be deleted. You can locate them again.").setNegativeButton("Cancel",null).setPositiveButton("Remove selection",new DialogInterface.OnClickListener(){public void onClick(DialogInterface d,int w){prefs.edit().remove("folder").putBoolean("detached",true).apply();refresh();}}).show();}
    @Override protected void onActivityResult(int req,int res,Intent data){super.onActivityResult(req,res,data);if(req!=25||res!=RESULT_OK||data==null||data.getData()==null)return;try{Uri u=data.getData();if(!"com.android.externalstorage.documents".equals(u.getAuthority())){manual();return;}String id=DocumentsContract.getTreeDocumentId(u);String[] a=id.split(":",2);if(a.length==2&&a[0].equalsIgnoreCase("primary")){save(new File("/storage/emulated/0",a[1]));}else manual();}catch(Exception e){manual();}}
    @Override public void onCreate(Bundle b){super.onCreate(b);setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);prefs=getSharedPreferences(PREF,0);
        FrameLayout root=new FrameLayout(this);root.setBackgroundColor(0xff21110b);
        ImageView bg=new ImageView(this);bg.setImageDrawable(art("launcher_background"));bg.setScaleType(ImageView.ScaleType.FIT_XY);root.addView(bg,new FrameLayout.LayoutParams(-1,-1));
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);root.addView(scroll,new FrameLayout.LayoutParams(-1,-1));panel=new LinearLayout(this);panel.setOrientation(1);panel.setPadding(dp(20),dp(24),dp(20),dp(22));scroll.addView(panel);
        TextView title=text("DEAD ISLAND\nRIPTIDE",30);title.setGravity(Gravity.CENTER);title.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);title.setShadowLayer(5,0,2,Color.BLACK);panel.addView(title);
        TextView credit=text("POPEYEPLAY  •  ARM64  •  VULKAN",13);credit.setGravity(Gravity.CENTER);credit.setShadowLayer(4,0,2,Color.BLACK);panel.addView(credit);
        Space space=new Space(this);panel.addView(space,new LinearLayout.LayoutParams(-1,dp(65),1));
        status=text("",13);status.setGravity(Gravity.CENTER);status.setBackgroundColor(0xb521100b);status.setPadding(dp(8),dp(8),dp(8),dp(8));panel.addView(status);
        play=imageButton(panel,"play_button","Play",new Runnable(){public void run(){if(available())startActivity(new Intent(LauncherActivity.this,RiptideActivity.class));else refresh();}});
        imageButton(panel,"game_files_management","Game files management",new Runnable(){public void run(){management.setVisibility(management.getVisibility()==View.VISIBLE?View.GONE:View.VISIBLE);}});
        management=new LinearLayout(this);management.setOrientation(1);panel.addView(management);management.setVisibility(View.GONE);
        imageButton(management,"locate_game_folder","Locate game folder",new Runnable(){public void run(){pick();}});
        imageButton(management,"change_game_folder","Change folder",new Runnable(){public void run(){pick();}});
        imageButton(management,"remove_game_files","Remove game folder selection",new Runnable(){public void run(){unlink();}});
        textButton(management,"Enter local folder path",new Runnable(){public void run(){manual();}});
        textButton(management,"Use installed GameFiles",new Runnable(){public void run(){save(defaultFolder(LauncherActivity.this));}});
        rendererStatus=text("NativeXRenderer  •  DiligentCore Vulkan",14);rendererStatus.setGravity(Gravity.CENTER);rendererStatus.setPadding(dp(8),dp(8),dp(8),dp(8));rendererStatus.setBackgroundColor(0xb521100b);panel.addView(rendererStatus);
        textButton(panel,"GRAPHICS & PERFORMANCE",new Runnable(){public void run(){advanced();}});
        textButton(panel, "CONTROLS & FPS", new Runnable() { public void run() {
            boolean opening = settings.getVisibility() != View.VISIBLE;
            settings.setVisibility(opening ? View.VISIBLE : View.GONE);
            if (opening) scroll.post(new Runnable() { public void run() {
                scroll.smoothScrollTo(0, settings.getTop() - dp(60));
            }});
        }});
        settings=new LinearLayout(this);settings.setOrientation(1);settings.setBackground(art("settings_panel"));settings.setPadding(dp(21),dp(80),dp(21),dp(40));panel.addView(settings);settings.setVisibility(View.GONE);
        check("Show rendered FPS (NativeX only)","icon_fps","fps",true);
        check("Touch controls","icon_touch","touch",true);
        slider("Control opacity %","opacity",55,20,100);
        slider("Aim sensitivity %","aim",100,30,200);
        setContentView(root);refresh();
    }
    static final int[] CAPS = {0,20,30,45,60,15}, AF={-1,0,2,3,4};
    static final String[] MODES = {"fit","stretch","fill","original"};
    static int mode(SharedPreferences prefs) {
        String stored = prefs.getString("displayMode","stretch");
        for(int i=0;i<MODES.length;i++) if(MODES[i].equals(stored)) return i;
        return 1;
    }
    static final int[] CACHE_MB = {64,128,256,384};
    static final int[] UPLOAD_BATCH = {0,16,32,64,128,256};
    static int index(SharedPreferences prefs, String key, int fallback, int length) {
        int i = prefs.getInt(key, fallback);
        return i >= 0 && i < length ? i : fallback;
    }
    Spinner choices(LinearLayout body, String label, String[] values, int selected) {
        TextView caption = text(label,14);
        caption.setPadding(0,dp(10),0,0);
        body.addView(caption);
        Spinner spinner = new Spinner(this, Spinner.MODE_DIALOG);
        spinner.setPrompt(label);
        ArrayAdapter<String> adapter = new ArrayAdapter<>(this,android.R.layout.simple_spinner_item,values);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        spinner.setAdapter(adapter);
        spinner.setSelection(selected);
        body.addView(spinner,new LinearLayout.LayoutParams(-1,dp(48)));
        return spinner;
    }
    CheckBox toggle(LinearLayout body, String label, String key, boolean fallback) {
        CheckBox c = new CheckBox(this);
        c.setText(label);
        c.setChecked(prefs.getBoolean(key,fallback));
        c.setMinHeight(dp(48));
        body.addView(c,new LinearLayout.LayoutParams(-1,-2));
        return c;
    }
    void advanced() {
        ScrollView scroll = new ScrollView(this);
        LinearLayout body = new LinearLayout(this);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(22),dp(12),dp(22),dp(12));
        scroll.addView(body);
        body.addView(text("NativeXRenderer  •  DiligentCore Vulkan\nChanges apply on the next launch.",13));
        final TextView tuningHeader=text("Advanced renderer tuning (6 settings)",16);
        body.addView(tuningHeader);
        body.addView(text("Upload lookahead requires Threaded rendering ON and Read buffers at draw time OFF (below in Graphics settings). Recording thread requires Detailed GPU pass logging OFF.",13));
        final Spinner uploadBatch=choices(body,"Vertex/index upload lookahead",new String[]{"Off","16 draws","32 draws","64 draws","128 draws","256 draws (default)"},index(prefs,"nxUploadBatch050",5,UPLOAD_BATCH.length));
        body.addView(text("Batches queued vertex/index uploads. Only active with threaded rendering and draw-time reads off. Smaller batches may reduce stale data or CPU work; compare visuals.",13));
        final CheckBox lean=toggle(body,"Lean D3D state tracking","nxLean050",true);
        body.addView(text("Follows setters only when they emit packets. Off uses full state tracking for comparison.",13));
        final CheckBox signature=toggle(body,"Shared pipeline resource layout","nxSignature050",true);
        body.addView(text("Shares layouts across game pipelines. Off uses per-pipeline layouts and disables pixel shader specialization. Alternate layouts use a separate disk cache.",13));
        final CheckBox compare=toggle(body,"Compare rewritten memory by bytes","nxCompare050",true);
        body.addView(text("Off uses hashes for unwatched pages instead of a CPU-side comparison copy. Benchmark both modes.",13));
        final CheckBox record=toggle(body,"Separate Vulkan command-recording thread","nxRecord050",false);
        body.addView(text("Experimental: runs DiligentCore operations on another thread. Requires threaded rendering and detailed GPU pass logging off. May increase CPU use or expose synchronization bugs.",13));
        final CheckBox dynamic=toggle(body,"Vulkan dynamic rendering","nxDynamic050",true);
        body.addView(text("Off requests the traditional render-pass path; driver support determines the active mode. Alternate modes use a separate disk cache.",13));
        body.addView(text("Rendering diagnostics",16));
        final Spinner verifyAt=choices(body,"Verify guest GPU state",new String[]{"Off (normal play)","Frame 120","Frame 600","Frame 1200","Frame 1800","Frame 2400","Frame 4200","Frame 6000"},index(prefs,"nxVerifyAt051",0,VERIFY_AT051.length));
        body.addView(text("Diagnostic only: compares two frames of intercepted draw state with the Xbox command processor. Adds CPU overhead and disables lean tracking. Keep off for FPS tests. Report appears eight guest frames later.",13));
        body.addView(text("Graphics & performance settings",18));
        final Preset[] sizes=Preset.values();
        String[] labels=new String[sizes.length];
        for(int i=0;i<sizes.length;i++)labels[i]=sizes[i].width+" × "+sizes[i].height;
        final Spinner preset=choices(body,"Graphics preset",new String[]{"Custom","Ultra Low","Very Low","Low","Medium","High","Original"},0);
        body.addView(text("Presets set resolution, texture detail, filtering and secondary targets. Original restores full-size targets and game filtering.",13));
        final Spinner size=choices(body,"Internal rendering resolution",labels,Preset.current(prefs).ordinal());
        body.addView(text("Lower sizes reduce pixel work. Touch controls stay at display resolution.",13));
        final Spinner mip=choices(body,"Scene texture detail",new String[]{"Original","Low • +1 mip","Very Low • +2 mips"},index(prefs,"mipBias",0,3));
        body.addView(text("Uses smaller mip levels for filtered scene textures. Fine details may soften.",13));
        final Spinner af=choices(body,"Anisotropic filtering",new String[]{"Game","Off","2×","4×","8×"},index(prefs,"afIndex",1,AF.length));
        body.addView(text("Higher values sharpen angled surfaces and require more texture samples.",13));
        final CheckBox scalePost=toggle(body,"Scale secondary targets","scalePost",true);
        body.addView(text("Scales eligible post effects with the scene. Turn off to compare full-size effects.",13));
        final Spinner display=choices(body,"Display scaling",new String[]{"Fit","Full Screen","Fill","Original"},mode(prefs));
        body.addView(text("Fit adds bars. Full Screen stretches. Fill crops. Original centers unscaled pixels.",13));
        final Spinner filter=choices(body,"Upscaling",new String[]{"Bilinear","FSR 1","NIS"},index(prefs,"nativeFilter",0,FILTERS.length));
        final Spinner sharp=choices(body,"Sharpening",new String[]{"Filter default","Off","25%","50%"},index(prefs,"nativeSharp",0,SHARPNESS.length));
        body.addView(text("Bilinear is lightest. Sharpening can improve edges but adds work.",13));
        final Spinner cap=choices(body,"FPS limit",new String[]{"Unlimited","20","30","45","60","15"},index(prefs,"capIndex",2,CAPS.length));
        final CheckBox sync=toggle(body,"VSync (FIFO)","vsync",true);
        body.addView(text("A lower cap may reduce heat. VSync waits for display refresh. Off requests mailbox when available.",13));
        final Spinner budget=choices(body,"Unused resolve cache",new String[]{"64 MB","128 MB","256 MB","384 MB"},index(prefs,"resolveIndex",1,CACHE_MB.length));
        body.addView(text("Lower values allow older unused render copies to be freed sooner. This is not a total GPU budget.",13));
        final CheckBox thread=toggle(body,"Threaded rendering","threaded",true);
        final CheckBox ordered=toggle(body,"Read buffers at draw time","nativeOrdered",true);
        final CheckBox overlap=toggle(body,"Overlap guest and renderer work","overlap",false);
        body.addView(text("A separate renderer can reduce CPU stalls. Draw-time reads disable early vertex and index uploads. Overlap waits for the submitted commands at each signal. Both controls require threading.",13));
        final Spinner workers=choices(body,"Memory comparison helpers",new String[]{"Automatic","None","1 worker","2 workers"},index(prefs,"checkThreads",0,4));
        final CheckBox preMap=toggle(body,"Preload guest memory pages","preMap",false);
        body.addView(text("Helpers use extra CPU cores. Preloading can reduce first-use stalls but increases startup memory pressure.",13));
        final CheckBox cache=toggle(body,"Persistent shader and pipeline cache","pipeline",true);
        final CheckBox bindings=toggle(body,"Reuse texture bindings","bindings",true);
        final CheckBox specialize=toggle(body,"Specialize pixel shaders","nativeSpecialize",true);
        body.addView(text("Disk caching speeds later launches. Binding reuse reduces CPU work. Specialization can shorten shaders but compiles more variants.",13));
        final CheckBox metrics=toggle(body,"Performance overlay","metrics",false);
        final CheckBox measure=toggle(body,"Detailed GPU pass logging","nativeMeasure",false);
        body.addView(text("Overlay samples rendered frames, draw counts and memory each second. GPU timing trails by at least 32 frames. Pass logging adds extra timestamps.",13));
        final Runnable save=()->{
            ordered.setEnabled(thread.isChecked());overlap.setEnabled(thread.isChecked());
            uploadBatch.setEnabled(thread.isChecked()&&!ordered.isChecked());
            record.setEnabled(thread.isChecked()&&!measure.isChecked());
            specialize.setEnabled(signature.isChecked());
            prefs.edit().putString(PRESET_KEY,sizes[size.getSelectedItemPosition()].name())
                .putInt("mipBias",mip.getSelectedItemPosition()).putInt("afIndex",af.getSelectedItemPosition())
                .putBoolean("scalePost",scalePost.isChecked()).putBoolean("threaded",thread.isChecked())
                .putBoolean("nativeOrdered",ordered.isChecked()).putBoolean("overlap",overlap.isChecked())
                .putInt("checkThreads",workers.getSelectedItemPosition()).putBoolean("preMap",preMap.isChecked())
                .putBoolean("metrics",metrics.isChecked()).putInt("capIndex",cap.getSelectedItemPosition())
                .putInt("resolveIndex",budget.getSelectedItemPosition()).putString("displayMode",MODES[display.getSelectedItemPosition()])
                .putBoolean("vsync",sync.isChecked()).putBoolean("pipeline",cache.isChecked())
                .putBoolean("bindings",bindings.isChecked()).putInt("nativeFilter",filter.getSelectedItemPosition())
                .putInt("nativeSharp",sharp.getSelectedItemPosition()).putBoolean("nativeSpecialize",specialize.isChecked())
                .putInt("nxVerifyAt051",verifyAt.getSelectedItemPosition())
                .putBoolean("nativeMeasure",measure.isChecked())
                .putInt("nxUploadBatch050",uploadBatch.getSelectedItemPosition())
                .putBoolean("nxLean050",lean.isChecked()).putBoolean("nxSignature050",signature.isChecked())
                .putBoolean("nxCompare050",compare.isChecked()).putBoolean("nxRecord050",record.isChecked())
                .putBoolean("nxDynamic050",dynamic.isChecked()).apply();
            int profile=size.getSelectedItemPosition()+1;
            if(mip.getSelectedItemPosition()!=mips[profile]||af.getSelectedItemPosition()!=afs[profile]||scalePost.isChecked()!=(profile<=4))profile=0;
            if(preset.getSelectedItemPosition()!=profile)preset.setSelection(profile);
        };
        final boolean[] applying={false};
        final Runnable changed=()->{if(!applying[0])save.run();};
        for(CheckBox box:new CheckBox[]{thread,ordered,overlap,scalePost,preMap,cache,bindings,specialize,metrics,measure,sync,lean,signature,compare,record,dynamic})
            box.setOnCheckedChangeListener((v,on)->changed.run());
        for(Spinner s:new Spinner[]{size,mip,af,display,filter,sharp,cap,budget,workers,uploadBatch,verifyAt})
            s.setOnItemSelectedListener(selection(changed));
        preset.setOnItemSelectedListener(selection(()->{
            int i=preset.getSelectedItemPosition();if(i==0)return;
            applying[0]=true;size.setSelection(i-1);mip.setSelection(mips[i]);af.setSelection(afs[i]);scalePost.setChecked(i<=4);
            applying[0]=false;save.run();
        }));
        save.run();
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("POPEYEPLAY • APK055 • NativeX").setView(scroll)
            .setNeutralButton("Reset to default",null).setPositiveButton("Done",null).create();
        dialog.setOnDismissListener(d->save.run());dialog.show();
        android.util.Log.i("RiptideUI","[RIPTIDE055] Single graphics dialog visible");
        dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(v->{
            applying[0]=true;
            size.setSelection(1);mip.setSelection(0);af.setSelection(1);scalePost.setChecked(true);
            display.setSelection(1);filter.setSelection(0);sharp.setSelection(0);cap.setSelection(2);budget.setSelection(1);
            workers.setSelection(0);thread.setChecked(true);ordered.setChecked(true);overlap.setChecked(false);
            preMap.setChecked(false);cache.setChecked(true);bindings.setChecked(true);specialize.setChecked(true);
            metrics.setChecked(false);measure.setChecked(false);sync.setChecked(true);verifyAt.setSelection(0);
            uploadBatch.setSelection(5);lean.setChecked(true);signature.setChecked(true);
            compare.setChecked(true);record.setChecked(false);dynamic.setChecked(true);
            applying[0]=false;save.run();scroll.smoothScrollTo(0,0);
        });
    }
    static final int[] mips={0,2,1,1,0,0,0}, afs={0,1,1,2,2,3,0};
    AdapterView.OnItemSelectedListener selection(final Runnable task){
        return new AdapterView.OnItemSelectedListener(){
            public void onItemSelected(AdapterView<?> view,View item,int position,long id){task.run();}
            public void onNothingSelected(AdapterView<?> view){}
        };
    }
    @Override protected void onResume(){super.onResume();if(status!=null)refresh();}
}
