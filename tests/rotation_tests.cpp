// Runs the production entry points with local SDK/window mocks. No game process
// is opened or started; all widget writes go to this test's private buffer.
#include <D2RLPlugin/api.h>
#include <Windows.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

namespace Fixture {
bool foreground=true,iconic=false,hookAvailable=true;
std::array<SHORT,256> keys{};
std::uint64_t tick=1000;
int hookStarts{},hookStops{},chains{};
HWND WINAPI Foreground() { return foreground?reinterpret_cast<HWND>(1):nullptr; }
DWORD WINAPI WindowThread(HWND,LPDWORD pid) { *pid=GetCurrentProcessId(); return GetCurrentThreadId(); }
BOOL WINAPI Iconic(HWND) { return iconic; }
SHORT WINAPI Key(int key) { return keys[static_cast<std::size_t>(key)]; }
ULONGLONG WINAPI Tick() { return tick; }
HHOOK WINAPI Hook(int,HOOKPROC,HINSTANCE,DWORD) { ++hookStarts; return hookAvailable?reinterpret_cast<HHOOK>(2):nullptr; }
BOOL WINAPI Unhook(HHOOK) { ++hookStops; return TRUE; }
LRESULT WINAPI Next(HHOOK,int,WPARAM,LPARAM) { ++chains; return 73; }
}
#define GetForegroundWindow Fixture::Foreground
#define GetWindowThreadProcessId Fixture::WindowThread
#define IsIconic Fixture::Iconic
#define GetAsyncKeyState Fixture::Key
#define GetTickCount64 Fixture::Tick
#define SetWindowsHookExW Fixture::Hook
#define UnhookWindowsHookEx Fixture::Unhook
#define CallNextHookEx Fixture::Next
#include "../src/plugin.cpp"
#undef GetForegroundWindow
#undef GetWindowThreadProcessId
#undef IsIconic
#undef GetAsyncKeyState
#undef GetTickCount64
#undef SetWindowsHookExW
#undef UnhookWindowsHookEx
#undef CallNextHookEx

namespace Fixture {
using namespace CharacterRotation;
unsigned checks{};
void Check(bool ok,const char* message) {
    ++checks; if(!ok) { std::fprintf(stderr,"FAIL: %s\n",message); std::exit(1); }
}
bool Near(float a,float b) { return std::fabs(a-b)<0.001f; }
std::vector<unsigned char> native;
bool capturedNative{};
std::string config="[character-rotation]\nenabled = true\ndegrees_per_second = 90.0\n[iht]\nexclude = false\n";
bool selector=true,modal=false,queryFailure=false,byteFailure=false,serviceFailure=false,installFailure=false;
int updates{},installs{},writes{},lookups{},releases{},registrations{};
float observedAngle{};
unsigned char observedDirty{};
alignas(16) std::array<unsigned char,0xf00> widget{};
template<class T> void Put(std::size_t offset,T value) { std::memcpy(widget.data()+offset,&value,sizeof(value)); }
std::uintptr_t __fastcall Forward(void* p) noexcept {
    ++updates; std::memcpy(&observedAngle,static_cast<unsigned char*>(p)+AngleOffset,4);
    observedDirty=static_cast<unsigned char*>(p)[DirtyOffset]; return 0x12345678;
}
bool __cdecl Ensure(const D2RL::PluginContext*,const char*) noexcept { return true; }
bool __cdecl Config(const D2RL::PluginContext*,char* out,uint32_t size,uint32_t*) noexcept {
    if(size<=config.size()) return false;
    std::memcpy(out,config.c_str(),config.size()+1); return true;
}
bool __cdecl Write(const D2RL::PluginContext*,const char*) noexcept { ++writes; return false; }
bool __cdecl Bytes(const D2RL::PluginContext*,uint64_t rva,const void* bytes,uint32_t size) noexcept {
    if(byteFailure) return false;
    if(capturedNative) return rva>=0x1000&&rva-0x1000+size<=native.size()
        &&std::memcmp(native.data()+rva-0x1000,bytes,size)==0;
    // Public test: mock SDK admission, not independent evidence of game bytes.
    for(const auto& guard:Native::Guards)
        if(rva==guard.rva&&size==guard.bytes.size())
            return std::memcmp(guard.bytes.data(),bytes,size)==0;
    return false;
}
bool __cdecl Install(const D2RL::PluginContext*,const D2RL::InlineHookRegistration* hook) noexcept {
    ++installs;
    if(installFailure||hook->rva!=Native::UpdateRva||hook->target!=reinterpret_cast<void*>(Update)||!hook->original) return false;
    *hook->original=reinterpret_cast<void*>(Forward); return true;
}
D2RL::Widgets::Result __cdecl Find(const D2RL::PluginContext*,const char* name,D2RL::Widgets::WidgetHandle* h) noexcept {
    if(queryFailure&&std::strcmp(name,"RenameCharacterModal")==0) return D2RL::Widgets::Result::Unavailable;
    if(std::strcmp(name,"CharacterSelectPanel")==0) { *h=1; ++lookups; return D2RL::Widgets::Result::Success; }
    if(std::strcmp(name,"RenameCharacterModal")==0) { *h=2; ++lookups; return D2RL::Widgets::Result::Success; }
    return D2RL::Widgets::Result::NotFound;
}
D2RL::Widgets::Result __cdecl State(const D2RL::PluginContext*,D2RL::Widgets::WidgetHandle h,D2RL::Widgets::State* state) noexcept {
    state->visible=h==1?selector:modal; state->enabled=true; return D2RL::Widgets::Result::Success;
}
D2RL::Widgets::Result __cdecl Release(const D2RL::PluginContext*,D2RL::Widgets::WidgetHandle) noexcept { ++releases; return D2RL::Widgets::Result::Success; }
D2RL::Lifecycle::Result __cdecl Register(const D2RL::PluginContext*,const D2RL::Lifecycle::GameplayEventListener*,D2RL::Lifecycle::ListenerHandle* h) noexcept {
    *h=static_cast<uint64_t>(++registrations); return D2RL::Lifecycle::Result::Success;
}
D2RL::SharedEvents::Result __cdecl Message(const D2RL::PluginContext*,const D2RL::SharedEvents::UiMessageListener*,D2RL::SharedEvents::ListenerHandle* h) noexcept {
    *h=static_cast<uint64_t>(++registrations); return D2RL::SharedEvents::Result::Success;
}
D2RL::WidgetService widgetService{.serviceSize=sizeof(D2RL::WidgetService),.serviceVersion=D2RL::WidgetService::AbiVersion};
D2RL::LifecycleService lifecycleService{.serviceSize=sizeof(D2RL::LifecycleService),.serviceVersion=D2RL::LifecycleService::AbiVersion};
D2RL::SharedEventService sharedService{.serviceSize=sizeof(D2RL::SharedEventService),.serviceVersion=D2RL::SharedEventService::AbiVersion};
D2RL::ServiceQueryResult __cdecl Query(const D2RL::PluginContext*,D2RL::ServiceId id,uint32_t,const void** out) noexcept {
    if(serviceFailure) return D2RL::ServiceQueryResult::Unavailable;
    if(id==D2RL::ServiceId::Widget) *out=&widgetService;
    else if(id==D2RL::ServiceId::Lifecycle) *out=&lifecycleService;
    else if(id==D2RL::ServiceId::SharedEvent) *out=&sharedService;
    else return D2RL::ServiceQueryResult::UnknownService;
    return D2RL::ServiceQueryResult::Success;
}
D2RL::PluginApi api{};
D2RL::PluginContext ctx{};
void Reset() {
    D2RLoaderUnloadPlugin(); rotation.Reset(); originalUpdate=Forward;
    foreground=true; iconic=false; hookAvailable=true; keys={}; tick=1000;
    selector=true; modal=false; queryFailure=byteFailure=serviceFailure=installFailure=false;
    updates=installs=writes=lookups=releases=registrations=hookStarts=hookStops=chains=0;
    inGame.store(false); inputWarning=false;
    widgetService.findPanel=Find; widgetService.getWidgetState=State; widgetService.releaseHandle=Release;
    lifecycleService.registerGameplayEventListener=Register; sharedService.registerUiMessageListener=Message;
    api={}; api.apiSize=sizeof(api); api.ensureConfig=Ensure; api.readConfig=Config; api.writeConfig=Write;
    api.checkExpectedBytes=Bytes; api.installInlineHook=Install; api.queryService=Query;
    ctx={}; ctx.contextSize=sizeof(ctx); ctx.abiVersion=5; ctx.api=&api;
    ctx.loadScope=D2RL::LoadScope::Mod; ctx.exeBase=0x140000000;
    widget.fill(0xa5); Put(0,ctx.exeBase+Native::WidgetVtable);
    Put(8,reinterpret_cast<std::uintptr_t>("Player")); Put(16,uint64_t{6});
    Put(0x30,uintptr_t{0});
    Put(0x51,static_cast<unsigned char>(1)); Put(AngleOffset,20.0f);
    Put(DirtyOffset,static_cast<unsigned char>(0)); Put(ModelOffset,3); Put(StateOffset,3);
}
void Start() { Check(D2RLoaderLoadPlugin(&ctx),"production load succeeds"); Check(installs==1&&registrations==3,"one native hook and SDK lifecycle/message listeners"); }
void Press(int key) { keys[static_cast<std::size_t>(key)]=static_cast<SHORT>(0x8000); Check(Keyboard(HC_ACTION,static_cast<WPARAM>(key),0)==1,"owned arrow consumed"); }
void Up(int key) { keys[static_cast<std::size_t>(key)]=0; Check(Keyboard(HC_ACTION,static_cast<WPARAM>(key),static_cast<LPARAM>(ULONG_PTR{1}<<31))==1,"owned release consumed"); }
void TickFrame(unsigned milliseconds=50) { tick+=milliseconds; Check(Update(widget.data())==0x12345678,"native return forwarded"); }
}
int main(int argc,char** argv) {
    using namespace Fixture;
    Check(argc==1||argc==2,"optional native capture argument");
    capturedNative=argc==2;
    if(capturedNative) {
        std::ifstream input(argv[1],std::ios::binary);
        native.assign(std::istreambuf_iterator<char>(input),{});
    }
    Check(!capturedNative||native.size()==30076928,"reviewed capture size when supplied");
    Settings parsed;
    Check(ParseSettings(config,parsed)&&parsed.enabled&&Near(parsed.speed,90),"defaults");
    Check(ParseSettings("[character-rotation]\nenabled=false\ndegrees_per_second=15\n[iht]\nexclude=true",parsed)&&!parsed.enabled,"IHT true accepted");
    for(auto invalid:{"nan","inf","14.9","361","90oops",""})
        Check(!ParseSettings(std::string("[character-rotation]\ndegrees_per_second=")+invalid,parsed),"invalid speed refused");
    Check(!ParseSettings("[character-rotation]\nenabled=1",parsed),"invalid boolean refused");
    Check(!ParseSettings("[character-rotation]\nenabled=true\nenabled=false",parsed),"duplicate refused");
    Reset(); Start(); TickFrame(); Check(Near(observedAngle,20),"native baseline"); Press(VK_RIGHT);
    TickFrame(); Check(Near(observedAngle,24.5f)&&observedDirty==1,"held right advances degrees");
    auto expected=widget;
    TickFrame(); Check(Near(observedAngle,29)&&widget==expected,"angle/dirty and all other widget bytes restored");
    Up(VK_RIGHT); TickFrame(); Check(Near(observedAngle,29),"release retains view");
    Press(VK_LEFT); TickFrame(); Check(Near(observedAngle,24.5f),"left reverses direction");
    Press(VK_RIGHT); TickFrame(); Check(Near(observedAngle,24.5f),"opposite arrows cancel");
    Up(VK_RIGHT); Up(VK_LEFT);
    Check(Keyboard(HC_ACTION,'A',0)==73&&Keyboard(-1,VK_LEFT,0)==73,"unowned events preserve hook chain");
    modal=true; TickFrame(); Check(!keyboardHook.load()&&Near(observedAngle,20),"modal restores baseline/removes input");
    Check(Keyboard(HC_ACTION,VK_LEFT,0)==73,"modal arrow passes through"); modal=false;
    TickFrame(); Press(VK_RIGHT); TickFrame();
    foreground=false; TickFrame(); Check(!keyboardHook.load()&&Near(observedAngle,20),"focus loss cleanup"); foreground=true;
    TickFrame(); keys[VK_CONTROL]=static_cast<SHORT>(0x8000);
    Check(Keyboard(HC_ACTION,VK_RIGHT,0)==73,"modified arrow passes through"); keys[VK_CONTROL]=0;
    queryFailure=true; TickFrame(); Check(!keyboardHook.load(),"unknown modal state fails closed"); queryFailure=false;
    TickFrame(); Press(VK_RIGHT); TickFrame(); Put(ModelOffset,4); TickFrame(); Check(Near(observedAngle,20),"new model resets angle");
    TickFrame(300); Check(Near(observedAngle,20),"stale frame resets angle");
    D2RL::Lifecycle::GameplayEvent event{.structSize=D2RL::Lifecycle::GameplayEventSize,.kind=D2RL::Lifecycle::GameplayEventKind::GameJoined};
    Gameplay(&ctx,&event,nullptr); Check(inGame.load()&&!keyboardHook.load(),"game join removes input");
    TickFrame(); Check(Near(observedAngle,20),"gameplay unchanged");
    event.kind=D2RL::Lifecycle::GameplayEventKind::GameLeft; Gameplay(&ctx,&event,nullptr); TickFrame();
    Check(keyboardHook.load()!=nullptr,"selector works after leaving game");
    selector=false; UiMessage(&ctx,nullptr,nullptr); Check(!keyboardHook.load(),"UI departure cleanup");
    Check(lookups==releases&&writes==0,"all handles released and configuration never saved");
    Reset(); serviceFailure=true; Check(!D2RLoaderLoadPlugin(&ctx)&&installs==0,"missing services refuse native hook");
    Reset(); byteFailure=true; Check(!D2RLoaderLoadPlugin(&ctx)&&installs==0,"instruction mismatch refuses native hook");
    Reset(); installFailure=true; Check(!D2RLoaderLoadPlugin(&ctx)&&!operational.load(),"hook failure inactive");
    Reset(); Start(); Put(0,uintptr_t{0}); TickFrame(); Check(!keyboardHook.load()&&Near(observedAngle,20),"foreign vtable untouched");
    Reset(); Start(); Put(StateOffset,1); TickFrame(); Check(!keyboardHook.load(),"unready model untouched");
    Reset(); Start(); alignas(16) std::array<unsigned char,0x88> parent{};
    Put(0x30,reinterpret_cast<std::uintptr_t>(parent.data())); TickFrame();
    Check(!keyboardHook.load()&&Near(observedAngle,20),"hidden ancestor leaves native rendering unchanged");
    Reset(); Start(); Put(AngleOffset,std::numeric_limits<float>::quiet_NaN()); TickFrame(); Check(!keyboardHook.load(),"invalid angle untouched");
    Reset(); Start(); hookAvailable=false; TickFrame(); Check(!keyboardHook.load()&&Near(observedAngle,20),"input failure leaves native update intact");
    const auto changed=WithAngle(widget.data(),20.0f,9.0f,true,[]{
        Put(AngleOffset,35.0f); Put(DirtyOffset,static_cast<unsigned char>(0)); return 42;
    });
    float retained{}; Read(widget.data(),AngleOffset,retained);
    Check(changed==42&&Near(retained,35)&&widget[DirtyOffset]==0,"nested native animation changes retained");
    RotationState longRun; longRun.Advance(1,1,1,false,true,360);
    for(uint64_t t=51;t<500001;t+=50) Check(std::isfinite(longRun.Advance(1,1,t,false,true,360))&&std::fabs(longRun.angle)<=180,"bounded repeated rotations");
    D2RLoaderUnloadPlugin();
    std::printf("Profile admission: %s.\n",capturedNative?"private native capture":"mocked SDK");
    std::printf("PASS: %u assertions; production load/update/input/lifecycle, native guards, configuration and widget preservation.\n",checks);
}
