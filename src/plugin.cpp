#include "character_rotation_version.h"
#include <D2RLPlugin/api.h>
#include <Windows.h>
#include "rotation.h"
#include "native_profile.h"
#include <atomic>
#include <cstring>

namespace CharacterRotation {
using UpdateFn=std::uintptr_t(__fastcall*)(void*) noexcept;
const D2RL::PluginContext* context{};
const D2RL::WidgetService* widgets{};
UpdateFn originalUpdate{};
Settings settings;
RotationState rotation;
std::atomic_bool operational{false},inGame{false};
std::atomic<HHOOK> keyboardHook{};
std::atomic_bool held[2]{},consumed[2]{};
std::atomic<DWORD> uiThread{};
std::atomic<void*> activeWidget{};
bool inputWarning{};
D2RL::Lifecycle::ListenerHandle gameplayListeners[2]{};
D2RL::SharedEvents::ListenerHandle messageListener{};

bool Memory(const void* ptr,std::size_t size,bool write=false) noexcept {
    auto p=reinterpret_cast<std::uintptr_t>(ptr);
    if(p<0x10000||!size||p>UINTPTR_MAX-size) return false;
    const auto end=p+size;
    while(p<end) {
        MEMORY_BASIC_INFORMATION info{};
        if(VirtualQuery(reinterpret_cast<void*>(p),&info,sizeof(info))!=sizeof(info)
            ||info.State!=MEM_COMMIT||(info.Protect&(PAGE_GUARD|PAGE_NOACCESS))) return false;
        const auto protection=info.Protect&0xff;
        if(protection!=PAGE_READONLY&&protection!=PAGE_READWRITE&&protection!=PAGE_WRITECOPY
            &&protection!=PAGE_EXECUTE_READ&&protection!=PAGE_EXECUTE_READWRITE&&protection!=PAGE_EXECUTE_WRITECOPY) return false;
        if(write&&protection!=PAGE_READWRITE&&protection!=PAGE_WRITECOPY
            &&protection!=PAGE_EXECUTE_READWRITE&&protection!=PAGE_EXECUTE_WRITECOPY) return false;
        const auto next=reinterpret_cast<std::uintptr_t>(info.BaseAddress)+info.RegionSize;
        if(next<=p) return false;
        p=next;
    }
    return true;
}
template<class T> bool Read(const void* ptr,std::size_t offset,T& out) noexcept {
    const auto p=reinterpret_cast<std::uintptr_t>(ptr);
    if(p>UINTPTR_MAX-offset||!Memory(reinterpret_cast<void*>(p+offset),sizeof(T))) return false;
    std::memcpy(&out,reinterpret_cast<void*>(p+offset),sizeof(T)); return true;
}
bool PlayerWidget(void* widget) noexcept {
    std::uintptr_t table{},name{}; std::uint64_t length{};
    return Read(widget,0,table)&&table==context->exeBase+Native::WidgetVtable
        &&Read(widget,8,name)&&Read(widget,16,length)&&length==6
        &&Memory(reinterpret_cast<void*>(name),6)&&std::memcmp(reinterpret_cast<void*>(name),"Player",6)==0;
}
bool VisibleAncestors(void* widget) noexcept {
    for(unsigned depth=0;depth<32&&widget;++depth) {
        unsigned char visible{}; void* parent{};
        if(!Read(widget,0x51,visible)||visible!=1||!Read(widget,0x30,parent)) return false;
        if(!parent) return true;
        widget=parent;
    }
    return false;
}
bool Foreground() noexcept {
    DWORD pid{}; const auto window=GetForegroundWindow();
    return window&&GetWindowThreadProcessId(window,&pid)==GetCurrentThreadId()
        &&pid==GetCurrentProcessId()&&!IsIconic(window);
}
// Each lookup handle is released in the same callback, including on failure.
enum class Visibility { Missing,Hidden,Visible,Unknown };
Visibility PanelVisibility(const char* name) noexcept {
    D2RL::Widgets::WidgetHandle handle{};
    const auto found=widgets->findPanel(context,name,&handle);
    if(found==D2RL::Widgets::Result::NotFound) return Visibility::Missing;
    if(found!=D2RL::Widgets::Result::Success||!handle) return Visibility::Unknown;
    D2RL::Widgets::State state{};
    const auto result=widgets->getWidgetState(context,handle,&state);
    const auto released=widgets->releaseHandle(context,handle);
    if(result!=D2RL::Widgets::Result::Success||released!=D2RL::Widgets::Result::Success) return Visibility::Unknown;
    return state.visible?Visibility::Visible:Visibility::Hidden;
}
bool SelectorActive() noexcept {
    if(!operational.load()||inGame.load()||!Foreground()||PanelVisibility("CharacterSelectPanel")!=Visibility::Visible) return false;
    constexpr const char* blockers[]{"CharacterCreatePanel","CharacterCreateNamePanel","CharacterDifficultyModal",
        "DeleteCharacterModal","RenameCharacterModal","ConvertCharacterModal","OptionsPanel","MessageModal"};
    for(auto name:blockers) {
        const auto visibility=PanelVisibility(name);
        if(visibility==Visibility::Visible||visibility==Visibility::Unknown) return false;
    }
    return true;
}
void ClearKeys() noexcept {
    for(unsigned i=0;i<2;++i) { held[i].store(false); consumed[i].store(false); }
}
void StopKeyboard() noexcept {
    if(auto hook=keyboardHook.exchange(nullptr)) UnhookWindowsHookEx(hook);
    ClearKeys(); uiThread.store(0); activeWidget.store(nullptr);
}
LRESULT CALLBACK Keyboard(int code,WPARAM key,LPARAM flags) noexcept {
    auto hook=keyboardHook.load();
    if(code!=HC_ACTION||(key!=VK_LEFT&&key!=VK_RIGHT)) return CallNextHookEx(hook,code,key,flags);
    const unsigned index=key==VK_LEFT?0u:1u;
    const bool up=(static_cast<ULONG_PTR>(flags)&(ULONG_PTR{1}<<31))!=0;
    if(up) {
        held[index].store(false);
        return consumed[index].exchange(false)?1:CallNextHookEx(hook,code,key,flags);
    }
    const bool modifiers=(GetAsyncKeyState(VK_CONTROL)&0x8000)||(GetAsyncKeyState(VK_MENU)&0x8000)
        ||(GetAsyncKeyState(VK_SHIFT)&0x8000);
    void* player=activeWidget.load();
    if(modifiers||!SelectorActive()||!PlayerWidget(player)||!VisibleAncestors(player)) {
        held[index].store(false);
        return CallNextHookEx(hook,code,key,flags);
    }
    held[index].store(true); consumed[index].store(true);
    return 1;
}
bool StartKeyboard() noexcept {
    if(keyboardHook.load()) return uiThread.load()==GetCurrentThreadId();
    auto hook=SetWindowsHookExW(WH_KEYBOARD,Keyboard,nullptr,GetCurrentThreadId());
    if(!hook) {
        if(!inputWarning) { context->LogWarn("Character Rotation could not attach arrow-key input to the selector UI thread."); inputWarning=true; }
        return false;
    }
    uiThread.store(GetCurrentThreadId()); keyboardHook.store(hook); return true;
}
std::uintptr_t __fastcall Update(void* widget) noexcept {
    if(!operational.load()||!PlayerWidget(widget)) return originalUpdate(widget);
    float base{}; int model{},state{}; unsigned char visible{},dirty{};
    auto* bytes=static_cast<unsigned char*>(widget);
    const bool valid=Read(widget,AngleOffset,base)&&Read(widget,ModelOffset,model)
        &&Read(widget,StateOffset,state)&&Read(widget,0x51,visible)&&Read(widget,DirtyOffset,dirty)
        &&visible==1&&dirty<=1&&model>=0&&model<=64&&state==3
        &&std::isfinite(base)&&std::fabs(base)<100000.0f
        &&Memory(bytes+AngleOffset,sizeof(float),true)&&Memory(bytes+DirtyOffset,1,true);
    const bool active=valid&&VisibleAncestors(widget)&&SelectorActive();
    if(!active||!StartKeyboard()) {
        const bool restore=valid&&rotation.widget==reinterpret_cast<std::uintptr_t>(widget)&&rotation.angle!=0;
        rotation.Reset(); StopKeyboard();
        if(restore) return WithAngle(bytes,base,0.0f,true,[&]{return originalUpdate(widget);});
        return originalUpdate(widget);
    }
    activeWidget.store(widget);
    bool left=held[0].load()&&(GetAsyncKeyState(VK_LEFT)&0x8000);
    bool right=held[1].load()&&(GetAsyncKeyState(VK_RIGHT)&0x8000);
    if((GetAsyncKeyState(VK_CONTROL)&0x8000)||(GetAsyncKeyState(VK_MENU)&0x8000)||(GetAsyncKeyState(VK_SHIFT)&0x8000)) left=right=false;
    const float offset=rotation.Advance(reinterpret_cast<std::uintptr_t>(widget),model,GetTickCount64(),left,right,settings.speed);
    return WithAngle(bytes,base,offset,offset!=0||left||right,[&]{return originalUpdate(widget);});
}
void __cdecl Gameplay(const D2RL::PluginContext*,const D2RL::Lifecycle::GameplayEvent* event,void*) noexcept {
    if(!D2RL::Lifecycle::HasGameplayEventField(event,D2RL::Lifecycle::GameplayEventRequiredSize)) return;
    if(event->kind==D2RL::Lifecycle::GameplayEventKind::GameJoined) { inGame.store(true); StopKeyboard(); }
    if(event->kind==D2RL::Lifecycle::GameplayEventKind::GameLeft) inGame.store(false);
}
D2RL::SharedEvents::UiMessageAction __cdecl UiMessage(const D2RL::PluginContext*,
    const D2RL::SharedEvents::UiMessageEvent*,void*) noexcept {
    // Messages are ordinary SDK callbacks. Screen changes are observed without
    // intercepting another plugin's selector event function.
    if(keyboardHook.load()&&!SelectorActive()) StopKeyboard();
    return D2RL::SharedEvents::UiMessageAction::Continue;
}
constexpr D2RL::PluginInfo Info{
    .infoSize=D2RL::PluginInfoSize,.abiVersion=D2RL_PLUGIN_ABI_VERSION,
    .id="character-rotation",.name="Character Rotation",.version=CHARACTER_ROTATION_VERSION,.author="MadMike",
    .description="Turn the selected character with the left and right arrow keys.",
    .flags=D2RL::PluginFlags::Client|D2RL::PluginFlags::ModScopedOnly|D2RL::PluginFlags::NativeHooks,
};
}
D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* { return &CharacterRotation::Info; }
D2RL_PLUGIN_EXPORT bool D2RLoaderLoadPlugin(const D2RL::PluginContext* ctx) noexcept {
    using namespace CharacterRotation;
    if(!D2RL::HasContext(ctx)||ctx->loadScope!=D2RL::LoadScope::Mod||!ctx->exeBase||!ctx->GetApi()) return false;
    context=ctx;
    std::array<char,65536> config{};
    if(!ctx->EnsureConfig()||!ctx->ReadConfig(config.data(),static_cast<unsigned>(config.size()))||!ParseSettings(config.data(),settings)) {
        ctx->LogError("Character Rotation: invalid configuration; use enabled=true/false and degrees_per_second=15..360."); return false;
    }
    if(!settings.enabled) { ctx->LogInfo("Character Rotation is disabled in its configuration."); return true; }
    const D2RL::LifecycleService* lifecycle{};
    const D2RL::SharedEventService* shared{};
    if(ctx->QueryService(&widgets)!=D2RL::ServiceQueryResult::Success
        ||!D2RL::HasWidgetServiceField(widgets,D2RL::WidgetServiceReleaseHandleFieldEnd)
        ||!widgets->findPanel||!widgets->getWidgetState||!widgets->releaseHandle
        ||ctx->QueryService(&lifecycle)!=D2RL::ServiceQueryResult::Success
        ||!D2RL::HasLifecycleServiceField(lifecycle,D2RL::LifecycleServiceRequiredSize)
        ||!lifecycle->registerGameplayEventListener
        ||ctx->QueryService(&shared)!=D2RL::ServiceQueryResult::Success
        ||!D2RL::HasSharedEventServiceField(shared,D2RL::SharedEventServiceRequiredSize)
        ||!shared->registerUiMessageListener) {
        ctx->LogError("Character Rotation requires widget, gameplay lifecycle and UI-message services."); return false;
    }
    for(const auto& guard:Native::Guards) if(!ctx->CheckExpectedBytes(guard.rva,guard.bytes.data(),static_cast<unsigned>(guard.bytes.size()))) {
        ctx->LogError("Character Rotation: native selector instructions do not match the audited layout; no changes installed."); return false;
    }
    for(unsigned i=0;i<2;++i) {
        D2RL::Lifecycle::GameplayEventListener listener{.structSize=D2RL::Lifecycle::GameplayEventListenerSize,
            .kind=i==0?D2RL::Lifecycle::GameplayEventKind::GameJoined:D2RL::Lifecycle::GameplayEventKind::GameLeft,.callback=Gameplay};
        if(lifecycle->registerGameplayEventListener(ctx,&listener,&gameplayListeners[i])!=D2RL::Lifecycle::Result::Success) return false;
    }
    const D2RL::SharedEvents::UiMessageListener message{.structSize=D2RL::SharedEvents::UiMessageListenerSize,.callback=UiMessage};
    if(shared->registerUiMessageListener(ctx,&message,&messageListener)!=D2RL::SharedEvents::Result::Success) return false;
    if(!ctx->InstallInlineHook(Native::UpdateRva,Native::UpdateEntry.data(),static_cast<unsigned>(Native::UpdateEntry.size()),Update,&originalUpdate)||!originalUpdate) {
        ctx->LogError("Character Rotation could not install its selector update hook."); return false;
    }
    operational.store(true);
    ctx->LogInfo("Character Rotation ready: hold Left or Right on the character selection screen."); return true;
}
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {
    CharacterRotation::operational.store(false); CharacterRotation::StopKeyboard();
}
