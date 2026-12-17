// Generated from retained D2R 3.4.95032 / D2RLoader 1.4.1 instructions.
// Capture SHA-256: 7a7a887eb7f49d0731030a94963d27d6a8da2043232efeb9e584866cd7ce53ba
#pragma once
#include <array>
#include <span>
#include <cstdint>
namespace CharacterRotation::Native {
inline constexpr std::uintptr_t UpdateRva=0x627d90,WidgetVtable=0x1d45608;
constexpr unsigned Nibble(char c) { return c>='0'&&c<='9'?unsigned(c-'0'):unsigned(c-'a'+10); }
template<std::size_t N> constexpr auto Hex(const char (&s)[N]) {
    std::array<std::uint8_t,(N-1)/2> a{};
    for(std::size_t i=0;i<a.size();++i) a[i]=static_cast<std::uint8_t>((Nibble(s[2*i])<<4)|Nibble(s[2*i+1]));
    return a;
}
struct Guard { std::uintptr_t rva; std::span<const std::uint8_t> bytes; };
inline constexpr auto UpdateEntry=Hex("48895c241048896c2418565741564883ec20488bd933ed");
inline constexpr auto WidgetState=Hex("8b89940e000085c9741883e901741b83e901746283f9010f849e010000e903020000488bcbe8134180038b8b500e0000e82433050084c0");
inline constexpr auto TransformContext=Hex("80bb4c0e0000007422f30f109b500d0000488d93400d0000f30f10934c0d00008b8b500e0000e86f1e05008b8b500e0000");
inline constexpr auto TransformFields=Hex("f20f1002f30f1099500d0000f20f1181400d00008b4208488d91400d0000f30f11914c0d00008981480d00008b89500e0000e989210500");
inline constexpr auto TransformEntry=Hex("83f9400f87d30100004c8bdc574881ecd00000004863c1488bfa4869c8e8010000450f2943c8440f28c2450f294bb8440f28cb488d055e26d902488b04014885c00f847f010000");
inline constexpr auto TransformAngle=Hex("f3440f59057ba264010f29b424c00000000f29bc24b0000000f3440f5e05b6276501f3440f5905310a6401410f28c0e87855c6000f28f80f28f00f57c9410f28c0f30f59f9e8a2b3c600");
inline constexpr auto TransformStore=Hex("f30f10174c8d4c2420f30f105f044c8d442430f30f106708488d542440f30f100df1096401488d4c2450f30f114c242cf30f11542440f30f115c2444f30f11642448f3440f114c2420f3440f114c2424f3440f114c2428f30f117c2430f30f11742434f30f117c2438f30f1144243cc744244c00000000e8c655bb000f285424508b83c00000000f285c246025ffff0f000f286424700f28ac24800000000f28bc24b00000000f28b424c00000000f11130f115b100f1163200f116b303dffff0f00753c0f1043400f104b500f1183800000000f1043600f118b900000000f104b700f1153400f115b500f1183a00000000f1163600f118bb00000000f116b70");
inline constexpr auto WidgetBaseLayout=Hex("488bd6e84a0d82ff488bc348896b3048897b3848897b4048897b4866c74350010140887b5248897b5848897b60");
inline constexpr auto WidgetVisibility=Hex("0fb641518851513ac2740f488b0184d2740448ff603048ff6038c3");
inline constexpr Guard Guards[]{
    {0x627d90,UpdateEntry},
    {0x627da7,WidgetState},
    {0x627f96,TransformContext},
    {0x627c70,TransformFields},
    {0x679e30,TransformEntry},
    {0x679ea4,TransformAngle},
    {0x679eee,TransformStore},
    {0x85543e,WidgetBaseLayout},
    {0x8580d0,WidgetVisibility},
};
}
