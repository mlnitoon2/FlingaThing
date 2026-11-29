package com.bigbluebubble.flingathing;
import android.app.Activity;
import android.os.Bundle;
import android.graphics.*;
import android.view.*;
import android.media.MediaPlayer;
import android.content.res.AssetFileDescriptor;
import java.io.*;
import java.nio.charset.StandardCharsets;

public final class FlingActivity extends Activity {
    static { System.loadLibrary("flingathing"); }
    static native void reset(int seed);
    static native boolean fling(float x,float y);
    static native float[] frame(float dt);
    static native int[] cell(String xml,String name);
    static native boolean loadPlayerAnimations(byte[] data);
    static native int[] playerFrame(float seconds);
    private GameView game;
    private MediaPlayer music;
    @Override public void onCreate(Bundle b){
        super.onCreate(b); immersive(); game=new GameView();setContentView(game);
    }
    private void immersive(){getWindow().getDecorView().setSystemUiVisibility(5894);}
    @Override public void onWindowFocusChanged(boolean focus){super.onWindowFocusChanged(focus);if(focus)immersive();}
    @Override protected void onPause(){super.onPause();if(music!=null)music.pause();if(game!=null)game.active=false;}
    @Override protected void onResume(){super.onResume();if(game!=null){game.active=true;game.last=0;game.invalidate();}if(music!=null)music.start();}
    @Override protected void onDestroy(){if(music!=null){music.release();music=null;}super.onDestroy();}
    @Override public void onBackPressed(){if(game!=null&&game.playing){game.playing=false;playMusic("menu_music");game.invalidate();}else super.onBackPressed();}
    private void playMusic(String name){
        if(music!=null){music.release();music=null;}
        try(AssetFileDescriptor a=getAssets().openFd("audio/music/"+name+".mp3")){
            music=new MediaPlayer();music.setDataSource(a.getFileDescriptor(),a.getStartOffset(),a.getLength());music.setLooping(true);music.prepare();music.start();
        }catch(Exception ex){if(music!=null)music.release();music=null;}
    }
    private Bitmap bitmap(String path){try(InputStream s=getAssets().open(path)){return BitmapFactory.decodeStream(s);}catch(IOException e){return null;}}
    private byte[] bytes(String path){
        try(InputStream s=getAssets().open(path);ByteArrayOutputStream o=new ByteArrayOutputStream()){
            byte[] b=new byte[4096];int n;while((n=s.read(b))!=-1)o.write(b,0,n);return o.toByteArray();
        }catch(IOException e){return new byte[0];}
    }
    private String string(String path){
        try(InputStream s=getAssets().open(path);ByteArrayOutputStream o=new ByteArrayOutputStream()){
            byte[] b=new byte[4096];int n;while((n=s.read(b))!=-1)o.write(b,0,n);return new String(o.toByteArray(),StandardCharsets.UTF_8);
        }catch(IOException e){return "";}
    }
    private final class GameView extends View {
        final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
        final Bitmap bg=bitmap("gfx/menus/menu_BG00.png"), title=bitmap("gfx/menus/title01.png"),
              player=bitmap("gfx/thing/thing01_sheet.png"), bubble=bitmap("gfx/bubble_particle.png"),
              atlas=bitmap("gfx/gameSprites1.png");
        final int[] pauseCell=cell(string("xml_resources/gameSprites1.xml"),"pause01.png");
        boolean playing=false,drag=false,active=true,paused=false;
        float downX,downY,tx,ty,scale=1,ox,oy;
        long last=0;
        float animationTime=0;
        float[] state;
        int best=getPreferences(0).getInt("best",0);
        GameView(){super(FlingActivity.this);reset(1);loadPlayerAnimations(bytes("xml_bin/player_sprite_anim.bin"));state=frame(0);playMusic("menu_music");}
        void image(Canvas c,Bitmap b,Rect source,float x,float y,float w,float h){if(b!=null)c.drawBitmap(b,source,new RectF(x,y,x+w,y+h),p);}
        void text(Canvas c,String s,float x,float y,float size){p.setColor(Color.WHITE);p.setTextSize(size);p.setTypeface(Typeface.DEFAULT_BOLD);p.setShadowLayer(2,1,1,Color.BLACK);c.drawText(s,x,y,p);p.clearShadowLayer();}
        void start(){reset((int)System.nanoTime());state=frame(0);playing=true;paused=false;last=0;animationTime=0;playMusic("music");invalidate();}
        @Override protected void onDraw(Canvas c){
            c.drawColor(Color.BLACK);scale=Math.min(getWidth()/320f,getHeight()/480f);ox=(getWidth()-320*scale)/2;oy=(getHeight()-480*scale)/2;
            c.save();c.translate(ox,oy);c.scale(scale,scale);c.clipRect(0,0,320,480);
            image(c,bg,null,0,0,320,480);
            if(!playing){
                image(c,title,null,0,15,320,300);text(c,"PLAY",130,345,25);text(c,"High score: "+best,82,400,18);
            }else{
                long now=System.nanoTime();float dt=last==0?0:(now-last)/1e9f;last=now;
                state=frame(paused?0:dt);
                if(!paused)animationTime+=Math.min(dt,.1f);
                if(state[3]>best){best=(int)state[3];getPreferences(0).edit().putInt("best",best).apply();}
                for(int i=7;i+1<state.length;i+=2){
                    float x=state[i],y=state[i+1];p.setColor(0x9989eaff);c.drawCircle(x,y,14,p);image(c,bubble,null,x-16,y-16,32,32);
                }
                float x=state[0],y=state[1];
                if(drag){p.setColor(Color.WHITE);p.setStrokeWidth(2);c.drawLine(x,y,x-(tx-downX),y-(ty-downY),p);}
                int[] r=playerFrame(animationTime);
                Rect crop=new Rect(0,0,150,150);
                if(r!=null&&r.length==4&&player!=null&&r[0]>=0&&r[1]>=0&&r[2]>r[0]&&r[3]>r[1]&&r[2]<=player.getWidth()&&r[3]<=player.getHeight())crop.set(r[0],r[1],r[2],r[3]);
                image(c,player,crop,x-36,y-36,72,72);
                text(c,"Score: "+(int)state[3],12,26,17);text(c,"Shots: "+(int)state[2],12,47,17);text(c,"Level "+(int)state[4],170,26,17);
                if(pauseCell!=null&&pauseCell.length==4)image(c,atlas,new Rect(pauseCell[0],pauseCell[1],pauseCell[0]+pauseCell[2],pauseCell[1]+pauseCell[3]),280,0,40,40);
                else text(c,"II",288,28,22);
                if(paused||state[5]!=0){p.setColor(0xAA000000);c.drawRect(0,0,320,480,p);text(c,paused?"Paused":"Game Over",90,210,26);text(c,paused?"Tap to resume":"Tap to retry",95,255,19);}
            }
            c.restore();if(playing&&!paused&&active&&state[5]==0)postInvalidateOnAnimation();
        }
        @Override public boolean onTouchEvent(android.view.MotionEvent e){
            float x=(e.getX()-ox)/scale,y=(e.getY()-oy)/scale;
            switch(e.getActionMasked()){
            case MotionEvent.ACTION_DOWN:
                if(!playing||state[5]!=0){start();return true;}
                if(paused){paused=false;last=0;invalidate();return true;}
                if(x>278&&y<48){paused=true;drag=false;invalidate();return true;}
                drag=state[6]==0&&Math.hypot(x-state[0],y-state[1])<75;
                downX=tx=x;downY=ty=y;return true;
            case MotionEvent.ACTION_MOVE:tx=x;ty=y;invalidate();return true;
            case MotionEvent.ACTION_UP:if(drag)fling(x-downX,y-downY);drag=false;invalidate();return true;
            case MotionEvent.ACTION_CANCEL:drag=false;invalidate();return true;
            default:return true;
            }
        }
    }
}
