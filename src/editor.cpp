#include "plugin.h"
#include <windowsx.h>
#include <gdiplus.h>
#include <string>
#include <array>
#include <memory>
using namespace Gdiplus;
namespace oh {
constexpr int W=1060,H=696;
constexpr DWORD white=0xfff3f3ff,muted=0xffa3a8c1,mint=0xff70ebde,line=0xff323448;
constexpr DWORD colors[]={0xff7ccfff,0xff8ca6ff,0xffb395fc,0xffe089ef,0xffff8bc2,0xffff878f,
                           0xffffab6e,0xffffd45e,0xffc3e781,0xff56e6c0,0xff6be6eb,0xff9cdaff};
const wchar_t* notes[]={L"C",L"C#",L"D",L"Eb",L"E",L"F",L"F#",L"G",L"Ab",L"A",L"Bb",L"B"};
static DWORD alpha(DWORD c,int a){return (c&0xffffff)|(DWORD(a)<<24);}
static float ypos(float v){return 321-5.05f*v;}
static int pc(int n){return (n%12+12)%12;}
static std::wstring chord(const Values& p,int stage,int root,bool detail=false){
    if(!stage) return detail?std::wstring(notes[pc(root)])+std::to_wstring(root/12-1):L"Unison";
    int mask=0;
    for(int b=0;b<branches;b++)mask|=1<<pc(root+pitch(p[node(stage,b)]));
    for(int i=0;i<12;i++)for(int third:{3,4}){
        int a=pc(i+third),b=pc(i+7);
        if(mask==((1<<i)|(1<<a)|(1<<b))){
            if(detail)return std::wstring(notes[i])+L"   ·   "+notes[b]+L"   ·   "+notes[a];
            return std::wstring(notes[i])+(third==3?L"m":L"");
        }
    }
    if(!detail)return L"Cluster "+std::to_wstring(stage);
    std::wstring s;
    for(int i=0;i<12;i++) if(mask&(1<<i)){if(!s.empty())s+=L"  ";s+=notes[i];}
    return s;
}
struct Canvas{
    Graphics& g;
    FontFamily family{L"Segoe UI"};
    StringFormat fmt;
    explicit Canvas(Graphics& graphics):g(graphics){
        fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);
    }
    void fill(float x,float y,float w,float h,DWORD c){
        SolidBrush b(c);g.FillRectangle(&b,x,y,w,h);
    }
    void dot(float x,float y,float r,DWORD c){
        SolidBrush b(c);g.FillEllipse(&b,x-r,y-r,2*r,2*r);
    }
    void stroke(float x,float y,float x2,float y2,DWORD c,float width=1){
        Pen pen(c,width);g.DrawLine(&pen,x,y,x2,y2);
    }
    void text(const wchar_t* s,float x,float y,float size,DWORD c=white,bool bold=false){
        Font font(&family,size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
        SolidBrush b(c);g.DrawString(s,-1,&font,PointF(x,y),&fmt,&b);
    }
    void haze(float x,float y,float r,DWORD c){
        GraphicsPath shape;shape.AddEllipse(x-r,y-r,2*r,2*r);
        PathGradientBrush b(&shape);b.SetCenterColor(c);
        Color edge(alpha(c,0));int n=1;b.SetSurroundColors(&edge,&n);
        g.FillEllipse(&b,x-r,y-r,2*r,2*r);
    }
    void button(float x,float y,float w,const wchar_t* s,bool on=false){
        GraphicsPath r;
        r.AddArc(x,y,12.f,12.f,180,90);r.AddArc(x+w-12,y,12.f,12.f,270,90);
        r.AddArc(x+w-12,y+20,12.f,12.f,0,90);r.AddArc(x,y+20,12.f,12.f,90,90);r.CloseFigure();
        SolidBrush b(on?0xff244347:0xff232438);g.FillPath(&b,&r);
        text(s,x+w/2,y+15,13,on?mint:white,true);
    }
};

// Keep one opaque frame per attached view. Moving a host window often exposes
// the same pixels many times between animation ticks.
struct Frame {
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP dib=nullptr;
    HGDIOBJ old=nullptr;
    void* bits=nullptr;
    std::vector<DWORD> backdrop;
    DWORD tint=0;
    Frame(){
        BITMAPINFO info{};
        auto& h=info.bmiHeader;
        h.biSize=sizeof h;h.biWidth=W;h.biHeight=-H;h.biPlanes=1;h.biBitCount=32;
        if(dc)dib=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(dib)old=SelectObject(dc,dib);
    }
    ~Frame(){
        if(old)SelectObject(dc,old);
        if(dib)DeleteObject(dib);
        if(dc)DeleteDC(dc);
    }
    void background(DWORD accent){
        // The two soft lights have no fine detail. Rasterize them at 1/8
        // resolution only when the chord color changes.
        if(tint!=accent){
            constexpr int height=573;
            backdrop.resize(W*height);
            Bitmap lights((W+7)/8,(height+7)/8,PixelFormat32bppPARGB);
            {
                Graphics g(&lights);
                g.Clear(Color(0xff12121f));
                g.ScaleTransform(.125f,.125f);
                Canvas c(g);
                c.haze(418,308,448,alpha(accent,35));
                c.haze(835,373,410,0x1aab62eb);
            }
            Bitmap full(W,height,W*4,PixelFormat32bppPARGB,(BYTE*)backdrop.data());
            Graphics g(&full);
            g.Clear(Color(0xff12121f));
            g.DrawImage(&lights,0,0,int(lights.GetWidth()*8),int(lights.GetHeight()*8));
            Canvas c(g);
            for(int i=0;i<85;i++)c.dot(float(25+(i*193)%1000),float(142+(i*179)%302),i%4?.6f:1.f,0x33bfc4e8);
            tint=accent;
        }
        memcpy(bits,backdrop.data(),backdrop.size()*sizeof(DWORD));
    }
};

struct Scene {
    Values values;
    int root,active,meter,tempo10,hover,drag;
    float position;
    bool preview,follow;
    bool operator==(const Scene& b)const{
        return position==b.position&&root==b.root&&active==b.active&&meter==b.meter&&
            tempo10==b.tempo10&&hover==b.hover&&drag==b.drag&&preview==b.preview&&
            follow==b.follow&&values==b.values;
    }
};
static constexpr wchar_t windowClass[]=L"OpenHarmonicTreeV1";
struct Editor {
    View api;
    std::atomic<U> refs{1};
    Plugin* p;
    HWND win=nullptr;
    ULONG_PTR token=0;
    bool follow=false;
    int drag=-1,startY=0,hover=-1;
    float origin=0,offset=46,scale=121;
    std::unique_ptr<Frame> frame;
    Scene shown{};
    bool valid=false,dirty=false;
    Editor(Plugin* owner);
    ~Editor(){detach();if(token)GdiplusShutdown(token);p->drop();}
    void detach(){
        if(win)DestroyWindow(win);
        frame.reset();
        UnregisterClass(windowClass,instance);
    }
    Scene scene()const{
        auto& d=p->display;
        return {p->snapshot(),d.root.load(),d.active.load(),int(ceilf(d.peak.load()*26)),
            int(roundf(d.tempo.load()*10)),hover,drag,d.position.load(),d.preview.load(),follow};
    }
    void refresh(){
        if(!dirty&&IsWindowVisible(win)&&(!valid||!(scene()==shown))){
            dirty=true;
            InvalidateRect(win,nullptr,FALSE);
        }
    }
    void paint(HDC dc,const RECT& rect,bool print=false){
        // Host exposes just blit. Only input, animation or an explicit snapshot
        // can request a new frame, even if the host clips part of the window.
        if(!valid||dirty||print){
            dirty=false;
            auto next=scene();
            if(!valid||(!(next==shown)&&(print||GetTickCount64()-lastDraw>=16))){
                lastDraw=GetTickCount64();
                GdiFlush();
                render(next);
                shown=next;valid=true;
            }
        }
        BitBlt(dc,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,
               frame->dc,rect.left,rect.top,SRCCOPY);
    }
    ULONGLONG lastDraw=0;
    void render(const Scene& s){
        const auto& v=s.values;
        int root=s.root<0?48:s.root;
        float t=s.position;bool live=t>=0;
        if(!live)t=v[Growth];
        int stage=std::clamp(int(t*8+.045f+v[Slide]*.455f),0,8);
        DWORD accent=colors[(pc(root)+stage*3)%branches];
        frame->background(accent);
        Bitmap image(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)frame->bits);
        Graphics g(&image);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Canvas c(g);
        // Header
        for(int b=0;b<5;b++) {
            Pen pen(colors[b*2],2.3f);
            g.DrawBezier(&pen,27.f,33.f,43.f,33.f,45.f,17.f+b*8,61.f,17.f+b*8);
        }
        c.text(L"OpenHarmonic",159,31,23,white,true);
        c.text(L"H A R M O N I C    T R E E",149,54,10,muted,true);
        c.button(310,16,206,titles[indexOf(Patch,v[Patch])]);
        c.button(526,16,198,sounds[indexOf(Instrument,v[Instrument])]);
        c.button(739,16,95,v[Playing]>.5f?L"Poly":L"Legato");
        c.button(844,16,89,modes[indexOf(Clock,v[Clock])],true);
        c.button(943,16,92,follow?L"Follow":L"Full tree",follow);
        c.text(chord(v,stage,root).c_str(),530,83,37,white,true);
        c.text(chord(v,stage,root,true).c_str(),530,115,14,muted,true);
        wchar_t buf[100];
        swprintf_s(buf,L"%.1f BPM     /     %d beats",s.tempo10*.1,duration(v[Length]));
        c.text(buf,109,104,13,muted);
        c.button(887,85,148,L"Hold to audition",s.preview);
        for(int i=0;i<26;i++)c.fill(887.f+i*5.7f,123,4,3,i<s.meter?mint:line);
        scale=follow?235.f:121.f;offset=follow?380-8*t*scale:46;
        float cursor=offset+t*8*scale;
        g.SetClip(RectF(18,130,1024,328));
        for(int i=0;i<=8;i++){
            float x=offset+i*scale;
            if(x<18||x>1040)continue;
            c.stroke(x,162,x,455,0x23c0c5e3);
            c.text(chord(v,i,root).c_str(),x,146,13,stage==i?white:muted,true);
        }
        for(int i=-24;i<=36;i+=12) c.stroke(25,ypos(float(i)),1035,ypos(float(i)),0x0dd5d9ff);
        // Draw future and elapsed pitch curves separately around the cursor.
        const int first=std::clamp(int((8-offset)*32/scale),0,256);
        const int last=std::clamp(int((1052-offset)*32/scale)+1,first,256);
        const int at=std::clamp(int(t*256),first,last);
        for(int b=0;b<branches;b++){
            DWORD col=colors[b];
            PointF pts[257];
            // Keep the cursor split and both ends of each horizontal run.
            int count=0,split=0;
            for(int j=first;j<=last;j++){
                float y=ypos(path(v,b,j/256.f));
                if(j!=at+1&&count>=2&&pts[count-1].Y==y&&pts[count-2].Y==y)--count;
                if(j==at)split=count;
                pts[count++]={offset+j*scale/32,y};
            }
            auto trace=[&](int from,int to,int a,float width){
                if(to<=from)return;
                Pen pen(alpha(col,a),width);pen.SetLineJoin(LineJoinRound);
                g.DrawLines(&pen,pts+from,to-from+1);
            };
            trace(split,count-1,live?88:177,1.6f);
            trace(0,split,22,9);trace(0,split,49,4);trace(0,split,253,2.1f);
            if(!follow)for(int column=1;column<=8;column++){
                int id=node(column,b);
                float x=offset+column*scale,y=ypos(float(pitch(v[id])));
                bool hot=hover==id||drag==id;
                c.dot(x,y,hot?6.f:3.3f,hot?white:col);
                if(hot){
                    swprintf_s(buf,L"%+d",pitch(v[id]));c.text(buf,x-18,y-12,13,white,true);
                }
            }
        }
        c.stroke(cursor,159,cursor,455,0x96ccedfc);
        int keys[128]; std::fill_n(keys,128,-1);
        for(int b=0;b<branches;b++){
            float x=path(v,b,t);
            int key=std::clamp(int(std::round(root+x)),0,127);
            keys[key]=b;
            float y=ypos(x);
            c.haze(cursor,y,19,alpha(colors[b],167));c.dot(cursor,y,5,colors[b]);c.dot(cursor,y,2.5f,white);
        }
        g.ResetClip();
        // Six octaves centered around the played root.
        int low=root-root%12-24;
        float kw=1008.f/42;
        for(int pass=0;pass<2;pass++){
            int w=0;
            for(int n=low;n<low+72;n++){
                int a=pc(n);bool black=a==1||a==3||a==6||a==8||a==10;
                if(black==bool(pass)){
                    int b=n>=0&&n<128?keys[n]:-1;
                    float x=26+w*kw-(black?kw*.32f:0);
                    float width=black?kw*.64f:kw-1.5f,height=black?34.f:56.f;
                    DWORD col=b>=0?colors[b]:(black?0xff101120:0xff292c40);
                    c.fill(x,462,width,height,col);
                    if(b>=0)c.haze(x+width/2,462+height,22,alpha(col,100));
                    if(!a && !black){
                        swprintf_s(buf,L"C%d",n/12-1);
                        c.text(buf,x+width/2,508,10,b>=0?0xff19152a:muted);
                    }
                }
                if(!black)w++;
            }
        }
        c.fill(26,533,1008,2,line);c.fill(26,533,1008*t,2,accent);
        c.dot(26+1008*t,534,4,accent);
        c.text(L"CC1   /   GROWTH",82,553,10,mint,true);
        c.text(follow?L"Follow playhead    ·    Switch to Full tree to edit":L"Drag a dot to retune   ·   Shift-drag to split   ·   Right-click to reset",530,553,12,muted);
        swprintf_s(buf,L"%d / 9     ·     %d active",stage+1,s.active);
        c.text(buf,964,553,12,muted);
        // The backdrop ends above the knobs, so playback can reuse this strip.
        if(valid&&s.drag==shown.drag&&v[Blend]==shown.values[Blend]&&
            std::equal(v.begin(),v.begin()+Clock,shown.values.begin()))return;
        g.SetSmoothingMode(SmoothingModeNone);
        c.fill(0,573,W,123,0xff171827);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        for(int i=0;i<11;i++){
            int id=i==10?Blend:i;
            float x=50+i*96.f,y=626;
            DWORD color=colors[11-i];
            c.text(labels[id],x,593,13,white,true);
            Pen base(line,4.5f),ring(color,4.5f);
            ring.SetStartCap(LineCapRound);ring.SetEndCap(LineCapRound);
            g.DrawArc(&base,x-20,y-20,40.f,40.f,135.f,270.f);
            g.DrawArc(&ring,x-20,y-20,40.f,40.f,135.f,270*v[id]);
            float theta=pi*(.75f+v[id]*1.5f);
            c.stroke(x+7*cosf(theta),y+7*sinf(theta),x+14*cosf(theta),y+14*sinf(theta),white,2);
            format(id,v[id],buf,100);c.text(buf,x,665,13,drag==id?white:color,true);
        }
    }
    std::array<bool,Count> group{};
    int hit(int x,int y){
        if(y>=575&&x>=2&&x<1058){int i=(x-2)/96;return i==10?int(Blend):i;}
        if(y>=524&&y<=543)return Growth;
        if(!follow&&y>=153&&y<=453) {
            int s=int((x-offset)/scale+.5f);
            if(s>=1&&s<=8&&std::abs(x-offset-s*scale)<10){
                float d=9;int best=-1;
                for(int b=0;b<branches;b++){
                    int id=node(s,b);float diff=std::abs(y-ypos(float(pitch(p->params[id]))));
                    if(diff<d){d=diff;best=id;}
                }
                return best;
            }
        }
        return -1;
    }
    void chooseChord(int stage){
        HMENU m=CreatePopupMenu();
        auto v=p->snapshot();
        int root=p->display.root.load();if(root<0)root=48;
        for(int i=0;i<24;i++){
            std::wstring label=std::wstring(notes[pc(root+i)])+(i>=12?L" minor":L" major");
            AppendMenuW(m,MF_STRING|(i==12?MF_MENUBARBREAK:0),i+1,label.c_str());
        }
        POINT pt;GetCursorPos(&pt);
        int k=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,win,nullptr)-1;
        DestroyMenu(m);
        if(k<0)return;
        for(int b=0;b<branches;b++){
            int i=node(stage,b);
            float dest=normPitch(voiceChord(v,stage,b,k%12,k>=12));
            if(dest!=v[i])p->change(i,dest);
        }
    }
    void menu(int id){
        HMENU m=CreatePopupMenu();
        int sel=indexOf(id,p->params[id]);
        auto item=[&](int i){
            wchar_t buf[128];format(id,float(i)/step(id),buf);
            AppendMenuW(m,MF_STRING|(sel==i?MF_CHECKED:0),i+1,buf);
        };
        if(id==Instrument){
            auto family=[&](const wchar_t* title,std::initializer_list<Sound> list,bool column=false){
                AppendMenuW(m,MF_STRING|MF_GRAYED|(column?MF_MENUBARBREAK:0),0,title);
                for(auto i:list)item(i);
            };
            family(L"STRINGS",{Atlas,Cello,Viola});
            family(L"WINDS AND BRASS",{Flute,Bassoon,Velvet,Golden,Trumpet,Horn});
            family(L"VOICES AND SYNTHS",{Vesper,Voices,Aurora,Square,Saw});
            family(L"KEYS AND ORGANS",{Felt,Tines,Drawbars,Pipes},true);
            family(L"BELLS AND MALLETS",{Prism,Celesta,Vibes,Marimba});
            family(L"PLUCKS AND BASS",{Silk,Nylon,Harp,Bass});
        }else for(int i=0;i<=step(id);i++)item(i);
        POINT pt;GetCursorPos(&pt);
        int k=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,win,nullptr)-1;
        DestroyMenu(m);
        if(k<0)return;
        if(id!=Patch){p->change(id,float(k)/step(id));return;}
        auto v=preset(k);
        for(int i=0;i<Count;i++)if(i!=Bend&&i!=Pedal&&i!=Playing&&p->params[i]!=v[i])p->change(i,v[i]);
    }
    void finish(){
        for(int i=0;i<Count;i++)if(group[i]){p->end(i);group[i]=false;}
        p->display.preview=false;drag=-1;
    }
    bool scrub=false;
    void mouse(UINT msg,int x,int y){
        if(msg==WM_LBUTTONUP){finish();if(GetCapture()==win)ReleaseCapture();return;}
        if(msg==WM_MOUSEMOVE){
            int id=hit(x,y);
            hover=id>=Nodes?id:-1;
            if(drag<0)return;
            float value=scrub?(x-26)/1008.f:origin+(startY-y)/(drag>=Nodes?303.f:150.f);
            for(int i=0;i<Count;i++)if(group[i])p->edit(i,value);
            return;
        }
        if(y>=16&&y<=48){
            if(x>=310&&x<=516)menu(Patch);
            else if(x>=526&&x<=724)menu(Instrument);
            else if(x>=739&&x<=834)p->change(Playing,1-p->params[Playing]);
            else if(x>=844&&x<=933)menu(Clock);
            else if(x>=943&&x<=1035)follow=!follow;
            return;
        }
        if(y>=132&&y<=157){
            int s=int((x-offset)/scale+.5f);
            if(s>0&&s<=8&&std::abs(x-offset-s*scale)<44)chooseChord(s);
            return;
        }
        if(x>=887&&x<=1035&&y>=85&&y<=117){SetCapture(win);p->display.preview=true;return;}
        drag=hit(x,y);if(drag<0)return;
        if(msg==WM_RBUTTONDOWN){p->change(drag,preset(indexOf(Patch,p->params[Patch]))[drag]);drag=-1;return;}
        origin=p->params[drag];startY=y;scrub=y<=543&&drag==Growth;
        group[drag]=true;
        if(drag>=Nodes&&!(GetKeyState(VK_SHIFT)&0x8000)){
            int s=1+(drag-Nodes)/branches;
            for(int b=0;b<branches;b++)if(p->params[node(s,b)]==origin)group[node(s,b)]=true;
        }
        SetCapture(win);
        for(int i=0;i<Count;i++)if(group[i])p->begin(i);
        if(scrub)mouse(WM_MOUSEMOVE,x,y);
    }
};

static LRESULT CALLBACK windowProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCCREATE){
        auto e=static_cast<Editor*>(reinterpret_cast<CREATESTRUCT*>(lp)->lpCreateParams);
        SetWindowLongPtr(w,GWLP_USERDATA,LONG_PTR(e));e->win=w;
    }
    auto e=reinterpret_cast<Editor*>(GetWindowLongPtr(w,GWLP_USERDATA));
    if(!e)return DefWindowProc(w,msg,wp,lp);
    switch(msg){
        case WM_PRINTCLIENT:e->paint((HDC)wp,{0,0,W,H},true);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);e->paint(dc,ps.rcPaint);EndPaint(w,&ps);return 0;}
        case WM_TIMER:e->refresh();return 0;
        case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MOUSEMOVE:case WM_LBUTTONUP:
            e->mouse(msg,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));e->refresh();return 0;
        case WM_CAPTURECHANGED:e->finish();e->refresh();return 0;
        case WM_NCDESTROY:
            KillTimer(w,1);e->finish();e->win=nullptr;e->valid=e->dirty=false;e->frame.reset();
            SetWindowLongPtr(w,GWLP_USERDATA,0);break;
    }
    return DefWindowProc(w,msg,wp,lp);
}
static Result supported(void*,const char* type){return type&&!strcmp(type,"HWND")?ok:no;}
static Result attach(void* ptr,void* parent,const char* type){
    Editor* e=(Editor*)ptr;
    if(!parent||supported(ptr,type)!=ok||e->win||!e->token)return no;
    e->frame.reset(new(std::nothrow) Frame);
    if(!e->frame||!e->frame->old)return no;
    WNDCLASS wc{};wc.lpfnWndProc=windowProc;wc.hInstance=instance;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=windowClass;
    if(!RegisterClass(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return no;
    HWND w=CreateWindowEx(0,windowClass,L"OpenHarmonic",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS,
        0,0,W,H,(HWND)parent,nullptr,instance,e);
    if(!w||!SetTimer(w,1,33,nullptr)){e->detach();return no;}
    return ok;
}
static Result sizeOfView(void*,RectI* r){*r={0,0,W,H};return ok;}
static Result keyEvent(void*,char16_t,short,short){return no;}
static Steinberg_IPlugViewVtbl viewTable{
    [](void* v,const ID iid,void** obj){
        *obj=nullptr;
        if(!same(iid,Steinberg_FUnknown_iid)&&!same(iid,Steinberg_IPlugView_iid))return unknown;
        ++((Editor*)v)->refs;*obj=v;return ok;
    },
    [](void* v){return ++((Editor*)v)->refs;},
    [](void* v){auto e=(Editor*)v;U n=--e->refs;if(!n)delete e;return n;},
    supported,attach,
    [](void* v){((Editor*)v)->detach();return ok;},
    [](void*,float){return no;},keyEvent,keyEvent,sizeOfView,
    [](void*,RectI*){return ok;},[](void*,Byte){return ok;},
    [](void*,Steinberg_IPlugFrame*){return ok;},[](void*){return no;},sizeOfView
};
Editor::Editor(Plugin* owner):api{&viewTable},p(owner){
    ++p->refs;
    GdiplusStartupInput input;GdiplusStartup(&token,&input,nullptr);
}
View* makeView(Plugin* p){return &(new Editor(p))->api;}
} // namespace oh
