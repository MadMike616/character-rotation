#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace CharacterRotation {
struct Settings { bool enabled=true; float speed=90.0f; };
inline std::string_view Trim(std::string_view s) noexcept {
    auto b=s.find_first_not_of(" \t\r\n");
    return b==s.npos?std::string_view{}:s.substr(b,s.find_last_not_of(" \t\r\n")-b+1);
}
// Read only this plugin's settings. IHT metadata, including either exclude
// value, is deliberately left alone. No configuration is rewritten.
inline bool ParseSettings(std::string_view text,Settings& out) noexcept {
    out={}; bool own=false,enabledSeen=false,speedSeen=false;
    if(text.starts_with("\xef\xbb\xbf")) text.remove_prefix(3);
    while(!text.empty()) {
        const auto end=text.find('\n'); auto line=Trim(text.substr(0,end));
        text=end==text.npos?std::string_view{}:text.substr(end+1);
        line=Trim(line.substr(0,line.find('#')));
        if(line.empty()) continue;
        if(line.front()=='[') { own=line=="[character-rotation]"; continue; }
        if(!own) continue;
        auto eq=line.find('='); if(eq==line.npos) return false;
        auto key=Trim(line.substr(0,eq)),value=Trim(line.substr(eq+1));
        if(key=="enabled") {
            if(enabledSeen||(value!="true"&&value!="false")) return false;
            out.enabled=value=="true"; enabledSeen=true;
        } else if(key=="degrees_per_second") {
            float speed{};
            const auto result=std::from_chars(value.data(),value.data()+value.size(),speed);
            if(speedSeen||result.ec!=std::errc{}||result.ptr!=value.data()+value.size()
                ||!std::isfinite(speed)||speed<15.0f||speed>360.0f) return false;
            out.speed=speed; speedSeen=true;
        } else return false;
    }
    return true;
}
struct RotationState {
    std::uintptr_t widget{};
    int model=-1;
    std::uint64_t lastTick{};
    float angle{};
    void Reset() noexcept { *this={}; model=-1; }
    float Advance(std::uintptr_t current,int instance,std::uint64_t tick,
        bool left,bool right,float speed) noexcept {
        if(widget!=current||model!=instance||tick<lastTick||tick-lastTick>250) {
            widget=current; model=instance; lastTick=tick; angle=0;
        }
        const auto elapsed=std::min<std::uint64_t>(tick-lastTick,50);
        lastTick=tick;
        const int direction=int(right)-int(left);
        angle=std::remainder(angle+static_cast<float>(direction)*speed*static_cast<float>(elapsed)/1000.0f,360.0f);
        return angle;
    }
};
// All offsets are admitted by the native instruction profile at startup.
inline constexpr std::size_t AngleOffset=0xd4c,DirtyOffset=0xe4c,ModelOffset=0xe50,StateOffset=0xe94;
// Restore only temporary values that are still ours after forwarding. If a
// native animation changed either field in the nested base update, retain it.
template<class Forward> auto WithAngle(unsigned char* widget,float base,float offset,
    bool force,Forward forward) noexcept -> decltype(forward()) {
    float* angle=reinterpret_cast<float*>(widget+AngleOffset);
    auto* dirty=widget+DirtyOffset;
    const auto savedDirty=*dirty;
    const float injected=base+offset;
    *angle=injected;
    if(force) *dirty=1;
    const auto result=forward();
    if(*angle==injected) *angle=base;
    if(force&&*dirty==1) *dirty=savedDirty;
    return result;
}
}
