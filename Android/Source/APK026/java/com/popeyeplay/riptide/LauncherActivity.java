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
    static File defaultFolder(Context c) {return new File(c.getExternalFilesDir(null),"GameFiles");}
    static File folder(Context c) {return new File(c.getSharedPreferences(PREF,0).getString("folder",defaultFolder(c).getAbsolutePath()));}
    static File named(File dir,String name) {
        File[] list=dir.listFiles(); if(list!=null) for(File f:list) if(f.getName().equalsIgnoreCase(name)) return f;
        return new File(dir,name);
    }
    static boolean valid(File f) {return named(f,"default.xex").isFile() && named(named(f,"di"),"Data0.pak").isFile();}
    SharedPreferences prefs; LinearLayout panel, settings, management; TextView status; ImageButton play;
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
        textButton(panel,"SETTINGS",new Runnable(){public void run(){settings.setVisibility(settings.getVisibility()==View.VISIBLE?View.GONE:View.VISIBLE);}});
        settings=new LinearLayout(this);settings.setOrientation(1);settings.setBackground(art("settings_panel"));settings.setPadding(dp(21),dp(80),dp(21),dp(40));panel.addView(settings);settings.setVisibility(View.GONE);
        LinearLayout res=row("icon_resolution");
        final String[] resolutions={"640x480","854x480","960x540","1280x720"};
        final TextView resolution=text("Game resolution: "+prefs.getString("resolution","854x480")+"  ▾",13);
        resolution.setGravity(Gravity.CENTER_VERTICAL);res.addView(resolution,new LinearLayout.LayoutParams(0,-1,1));
        res.setOnClickListener(new View.OnClickListener(){public void onClick(View v){
            int selected=1;for(int i=0;i<resolutions.length;i++)if(resolutions[i].equals(prefs.getString("resolution","854x480")))selected=i;
            new AlertDialog.Builder(LauncherActivity.this).setTitle("Game video mode (next launch)").setSingleChoiceItems(resolutions,selected,new DialogInterface.OnClickListener(){public void onClick(DialogInterface dialog,int which){prefs.edit().putString("resolution",resolutions[which]).apply();resolution.setText("Game resolution: "+resolutions[which]+"  ▾");dialog.dismiss();}}).setNegativeButton("Cancel",null).show();
        }});
        check("Show presentation FPS","icon_fps","fps",true);check("Touch controls","icon_touch","touch",true);check("Skip incomplete shader frames","icon_graphics","skip",true);check("Force FIFO presentation","icon_display","vsync",true);slider("Control opacity %","opacity",55,20,100);slider("Aim sensitivity %","aim",100,30,200);
        setContentView(root);refresh();
    }
    @Override protected void onResume(){super.onResume();if(status!=null)refresh();}
}