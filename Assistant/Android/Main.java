package edu.groupfive.watch;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Bundle;
import android.speech.*;
import android.view.*;
import android.widget.*;
import android.graphics.Color;
import java.net.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.concurrent.*;

public class Main extends Activity {
    private final ExecutorService sender=Executors.newSingleThreadExecutor();
    private volatile Socket socket;
    private volatile int epoch;
    private EditText host,pin,question;
    private TextView state,log;
    private Button connect;
    private SpeechRecognizer speech;
    private String rid="",partial="";
    private boolean foreground,recording;
    private LinearLayout root;

    private TextView label(String s,int size){
        TextView t=new TextView(this);
        t.setText(s); t.setTextSize(size); t.setTextColor(0xff56351e);
        t.setPadding(0,12,0,12);root.addView(t);return t;
    }
    private EditText field(String hint){
        EditText e=new EditText(this);e.setHint(hint);e.setTextColor(0xff392414);
        e.setHintTextColor(0xff886f58);e.setSingleLine(true);root.addView(e);return e;
    }
    private Button button(String text,View.OnClickListener action){
        Button b=new Button(this);b.setText(text);b.setOnClickListener(action);
        b.setTextColor(0xff352714);b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(0xffffd18a));
        root.addView(b);return b;
    }
    @Override public void onCreate(Bundle saved){
        super.onCreate(saved);
        ScrollView area=new ScrollView(this);root=new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);root.setPadding(40,64,40,72);
        area.setBackgroundColor(0xfffff2cc);area.addView(root);setContentView(area);
        label("Group5  手表语音助手",24);
        state=label("未连接",18);
        host=field("电脑局域网 IPv4 地址");
        host.setText(getPreferences(0).getString("host",""));
        pin=field("电脑显示的六位配对码");pin.setInputType(18);pin.setSaveEnabled(false);
        connect=button("连接中转服务",v->toggle());
        label("保持前台。连接后，手表按键可启动麦克风。系统识别可能使用联网服务。",15);
        question=field("按手表键后说话，或在这里输入问题");
        button("重新听写",v->listen());
        button("发送文字到手表",v->submit(question.getText().toString()));
        log=label("等待连接",14);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }
    private void note(String s){
        String text=s+"\n"+log.getText();
        log.setText(text.substring(0,Math.min(text.length(),600)));
    }
    private void toggle(){
        if(socket!=null || connect.getText().equals("断开")){
            ++epoch;close();reset();connect.setText("连接中转服务");state.setText("已断开");return;
        }
        String ip=host.getText().toString().trim(),code=pin.getText().toString();
        if(!ip.matches("[0-9]{1,3}(\\.[0-9]{1,3}){3}") || !code.matches("[0-9]{6}")){
            note("请检查地址和配对码");return;
        }
        if(checkSelfPermission(Manifest.permission.RECORD_AUDIO)!=PackageManager.PERMISSION_GRANTED)
            requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO},1);
        getPreferences(0).edit().putString("host",ip).apply();
        int id=++epoch;connect.setText("断开");state.setText("正在连接");
        new Thread(()->network(id,ip,code)).start();
    }
    private void close(){try{if(socket!=null)socket.close();}catch(IOException ignored){} socket=null;}
    private static void write(Socket s,String line)throws IOException{
        s.getOutputStream().write((line+"\n").getBytes(StandardCharsets.US_ASCII));
    }
    private void network(int id,String ip,String code){
        while(epoch==id){
            try(Socket sock=new Socket()){
                sock.connect(new InetSocketAddress(ip,8765),4000);
                if(epoch!=id)return;
                sock.setSoTimeout(15000);socket=sock;
                write(sock,"P "+code);
                BufferedReader r=new BufferedReader(new InputStreamReader(sock.getInputStream(),StandardCharsets.US_ASCII));
                boolean ping=false;
                while(epoch==id){
                    try{
                        String line=r.readLine(); if(line==null)break;
                        ping=false;
                        runOnUiThread(()->{if(id==epoch)receive(line);});
                        if(line.equals("DENIED")||line.equals("BUSY"))return;
                    }catch(SocketTimeoutException ex){
                        if(ping)break;
                        write(sock,"PING"); ping=true;
                    }
                }
            }catch(IOException ignored){}
            if(id!=epoch)return;
            socket=null;
            runOnUiThread(()->{if(id==epoch){reset();state.setText("连接中断，正在重连");}});
            try{Thread.sleep(3000);}catch(InterruptedException e){return;}
        }
    }
    private void receive(String line){
        if(line.equals("ONLINE")){state.setText("电脑已连接 · 等待手表");return;}
        if(line.equals("PONG"))return;
        if(line.equals("BUSY")||line.equals("DENIED")){
            toggle();note("配对码错误或已有手机连接");return;
        }
        note(line);
        if(line.startsWith("START ")){
            reset();rid=line.substring(6);question.setText("");state.setText("手表已连接 · 可输入问题");listen();
        }else if(line.equals("STOP "+rid)){
            if(recording)speech.stopListening();else submit(question.getText().toString());
        }else if(line.equals("CANCEL "+rid)){
            reset();state.setText("电脑已连接 · 等待手表");
        }else if(line.equals("RECEIVED "+rid)){
            state.setText("问题已转交手表，等待手表确认");stopMic();
        }
    }
    private void submit(String text){
        if(rid.isEmpty()||socket==null){note("请先按手表按键");return;}
        byte[] data=text.trim().getBytes(StandardCharsets.UTF_8);
        if(data.length==0||data.length>384){note("请输入 1 至 384 字节的问题");return;}
        stopMic();
        StringBuilder line=new StringBuilder("TEXT "+rid+" ");
        for(byte b:data)line.append(String.format("%02x",b&255));
        Socket target=socket;
        sender.execute(()->{try{write(target,line.toString());}catch(IOException e){runOnUiThread(()->note("发送失败"));}});
    }
    private void stopMic(){
        recording=false;
        if(speech!=null){speech.cancel();speech.destroy();speech=null;}
    }
    private void reset(){rid="";partial="";stopMic();}
    private void listen(){
        if(rid.isEmpty()){note("请先按手表按键");return;}
        if(!foreground || checkSelfPermission(Manifest.permission.RECORD_AUDIO)!=0 ||
                !SpeechRecognizer.isRecognitionAvailable(this)){
            note("无法听写，请检查前台、权限、系统语音服务或手动输入");return;
        }
        stopMic();partial="";
        speech=SpeechRecognizer.createSpeechRecognizer(this);
        speech.setRecognitionListener(new Session(speech,rid));
        Intent i=new Intent(RecognizerIntent.ACTION_RECOGNIZE_SPEECH);
        i.putExtra(RecognizerIntent.EXTRA_LANGUAGE_MODEL,RecognizerIntent.LANGUAGE_MODEL_FREE_FORM);
        i.putExtra(RecognizerIntent.EXTRA_LANGUAGE,"zh-CN");
        i.putExtra(RecognizerIntent.EXTRA_PARTIAL_RESULTS,true);
        recording=true;speech.startListening(i);
    }
    private String result(Bundle b){
        ArrayList<String> list=b.getStringArrayList(SpeechRecognizer.RESULTS_RECOGNITION);
        return list==null || list.isEmpty()?"":list.get(0);
    }
    // Late callbacks from a cancelled session must not submit under a newer id.
    private final class Session implements RecognitionListener {
    final SpeechRecognizer owner;
    final String id;
    Session(SpeechRecognizer owner,String id){this.owner=owner;this.id=id;}
    boolean active(){return recording && owner==speech && id.equals(rid);}
    public void onResults(Bundle b){
        if(!active())return;
        String s=result(b);if(s.isEmpty())s=partial;
        question.setText(s);submit(s);
    }
    public void onPartialResults(Bundle b){if(active()){partial=result(b);question.setText(partial);}}
    public void onReadyForSpeech(Bundle b){if(active())state.setText("正在聆听 · 请说中文");}
    public void onError(int code){if(active()){recording=false;state.setText("请重试或输入文字");note("系统识别错误 "+code);}}
    public void onBeginningOfSpeech(){}
    public void onRmsChanged(float f){}
    public void onBufferReceived(byte[] b){}
    public void onEndOfSpeech(){}
    public void onEvent(int e,Bundle b){}
    }
    @Override protected void onResume(){super.onResume();foreground=true;}
    @Override protected void onPause(){foreground=false;stopMic();super.onPause();}
    @Override protected void onDestroy(){++epoch;close();reset();sender.shutdownNow();super.onDestroy();}
}
