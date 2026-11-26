#include "lab/image.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
void check(bool condition,const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}
void near(int got,int want,int tolerance,const char *message) {
    check(std::abs(got-want)<=tolerance,std::string(message)+": got "+std::to_string(got)+", expected "+std::to_string(want));
}
template<class F> void rejects(F fn,const char *message) {
    bool caught=false;
    try { fn(); } catch (const std::exception &) { caught=true; }
    check(caught,message);
}
bool same(LabRgb a,LabRgb b) { return a.r==b.r && a.g==b.g && a.b==b.b; }
void check_padding(const lab::Frame &f) {
    for (const auto &p:f.planes) for (std::size_t y=0;y<p.rows;++y)
        for (std::size_t x=p.row_bytes;x<p.stride;++x)
            check(f.bytes.at(p.offset+y*p.stride+x)==0xcd,"row padding was overwritten");
}
void stride_test() {
    check(lab_align_up(1400,100)==1400,"aligned stride");
    check(lab_align_up(1400,256)==1536,"slide 13 stride example");
    check(lab_align_up(15,8)==16,"RGB24 width 5 stride");
    check(lab_align_up(15,7)==21,"non-power-of-two alignment");
    check(lab_align_up(0,4)==0,"empty row");
    check(lab_align_up(3,0)==0,"reject zero alignment");
    check(lab_align_up(std::numeric_limits<std::size_t>::max(),2)==0,"overflow detection");
}
void raw10_test() {
    const std::uint8_t le[]={0x45,0x03},be[]={0x03,0x45},masked[]={0xff,0xff};
    check(lab_load_raw10(le,0)==837,"RAW10 little endian");
    check(lab_load_raw10(be,1)==837,"RAW10 big endian");
    check(lab_load_raw10(masked,0)==1023,"upper six bits ignored");
    check(lab_load_raw10(le,1)!=837,"wrong endian must change sample");
}
void rgb_to_yuv_test() {
    struct Vector { LabRgb rgb; LabMatrix matrix; LabRange range; LabYuv want; };
    const Vector vectors[]={
        {{0,0,0},LAB_BT601,LAB_LIMITED,{16,128,128}},
        {{255,255,255},LAB_BT709,LAB_LIMITED,{235,128,128}},
        {{255,0,0},LAB_BT601,LAB_LIMITED,{81,90,240}},
        {{0,0,255},LAB_BT601,LAB_LIMITED,{41,240,110}},
        {{255,0,0},LAB_BT709,LAB_LIMITED,{63,102,240}},
        {{0,255,0},LAB_BT709,LAB_LIMITED,{173,42,26}},
        {{0,0,255},LAB_BT709,LAB_LIMITED,{32,240,118}},
        {{255,0,0},LAB_BT601,LAB_FULL,{76,85,255}},
        {{255,0,0},LAB_BT709,LAB_FULL,{54,99,255}},
        {{0,0,0},LAB_BT709,LAB_FULL,{0,128,128}}
    };
    for (const auto &v:vectors) {
        const auto p=lab_rgb_to_yuv(v.rgb,v.matrix,v.range);
        near(p.y,v.want.y,0,"Y vector"); near(p.u,v.want.u,0,"Cb vector"); near(p.v,v.want.v,0,"Cr vector");
    }
}
void yuv_to_rgb_test() {
    check(same(lab_yuv_to_rgb({16,128,128},LAB_BT601,LAB_LIMITED),{0,0,0}),"limited black");
    check(same(lab_yuv_to_rgb({235,128,128},LAB_BT709,LAB_LIMITED),{255,255,255}),"limited white");
    const auto red=lab_yuv_to_rgb({81,90,240},LAB_BT601,LAB_LIMITED);
    near(red.r,255,1,"red inverse R"); near(red.g,0,1,"red inverse G"); near(red.b,0,1,"red inverse B");
    // Exercise inverse conversion independently of the forward implementation.
    check(same(lab_yuv_to_rgb({90,128,128},LAB_BT709,LAB_FULL),{90,90,90}),"full neutral gray");
    check(same(lab_yuv_to_rgb({0,128,128},LAB_BT709,LAB_LIMITED),{0,0,0}),"below black clips");
}
void average_test() {
    const std::uint8_t a[]={0,255},b[]={0,1,2,3},c[]={255,255,255,255};
    check(lab_average(a,2)==128,"mean rounds .5 upward");
    check(lab_average(b,4)==2,"2x2 mean");
    check(lab_average(c,4)==255,"sum does not overflow uint8_t");
    check(lab_average(a,0)==0,"empty average contract");
}
void processing_test() {
    check(lab_adjust_channel(100,1.5,10)==160,"gain then brightness");
    check(lab_adjust_channel(250,2,20)==255,"upper clip");
    check(lab_adjust_channel(10,1,-40)==0,"lower clip");
    check(lab_adjust_channel(1,0.5,0)==1,"rounding");
    lab::Config c; c.flip_x=true;
    auto im=lab::make_rgb(3,2);
    im.pixels={{10,20,30},{40,50,60},{70,80,90},{1,2,3},{4,5,6},{7,8,9}};
    lab::process(im,c);
    check(same(im.at(0,0),{70,80,90}) && same(im.at(2,1),{1,2,3}),"horizontal flip including odd width");
}
void layout_test() {
    using lab::Format;
    const std::vector<std::pair<Format,std::size_t>> sizes={
        {Format::RGB24,48},{Format::BGR24,48},{Format::RGBP,48},{Format::GRAY8,16},
        {Format::I444,48},{Format::I422,32},{Format::NV16,32},{Format::UYVY,32},
        {Format::I420,24},{Format::NV12,24},{Format::NV21,24}};
    for (const auto &v:sizes) check(lab::make_frame(4,4,v.first,1).bytes.size()==v.second,"4x4 tight size: "+lab::to_string(v.first));
    const auto p=lab::make_frame(4,4,Format::I420,8);
    check(p.bytes.size()==64 && p.planes[1].offset==32 && p.planes[2].offset==48,"per-plane padding and offsets");
    rejects([]{lab::make_frame(3,4,Format::NV12,1);},"reject odd NV12 width");
    rejects([]{lab::make_frame(4,3,Format::I420,1);},"reject odd I420 height");
    check(lab::make_frame(4,3,Format::I422,1).bytes.size()==24,"4:2:2 permits odd height");
    rejects([]{lab::make_frame(-2,4,Format::RGB24,1);},"reject negative dimensions");
    rejects([]{lab::make_frame(4,4,Format::RGB24,0);},"reject zero alignment");
}
void pack420_test() {
    using lab::Format;
    std::vector<LabYuv> full;
    for (int i=0;i<8;++i) full.push_back({static_cast<std::uint8_t>(10+i),static_cast<std::uint8_t>(20+2*i),static_cast<std::uint8_t>(220-2*i)});
    auto nv12=lab::make_frame(4,2,Format::NV12,1);
    lab::pack420(full,nv12);
    const std::vector<std::uint8_t> expected={10,11,12,13,14,15,16,17,25,215,29,211};
    check(nv12.bytes==expected,"NV12 golden bytes: Y then interleaved averaged Cb,Cr");
    auto nv21=lab::make_frame(4,2,Format::NV21,1); lab::pack420(full,nv21);
    check(nv21.bytes[8]==215 && nv21.bytes[9]==25 && nv21.bytes[10]==211 && nv21.bytes[11]==29,"NV21 VU order");
    auto i420=lab::make_frame(4,2,Format::I420,4); lab::pack420(full,i420);
    check(i420.bytes[8]==25 && i420.bytes[9]==29 && i420.bytes[12]==215 && i420.bytes[13]==211,"I420 separate planes and padded offsets");
    check_padding(i420);
}
void demosaic_test() {
    lab::SensorFrame f;
    f.width=4; f.height=4; f.format=lab::Sensor::RGGB8; f.row_bytes=4; f.stride=8;
    f.bytes.assign(32,0xcd);
    for (int y=0;y<4;++y) for (int x=0;x<4;++x)
        f.bytes[static_cast<std::size_t>(y)*8+x]=(!(y%2) && !(x%2)) ? 200 : (y%2 && x%2) ? 50 : 100;
    auto rgb=lab::demosaic(f);
    for (const auto p:rgb.pixels) check(same(p,{200,100,50}),"constant-color Bayer including borders");
    // Measured sensor values must be preserved at their own color sites.
    f.bytes[0]=240; rgb=lab::demosaic(f);
    check(rgb.at(0,0).r==240,"preserve measured red");
    lab::Config c; c.width=8; c.height=6; c.pattern="gradient"; c.input=lab::Sensor::RGGB10LE;
    const auto le=lab::decode_sensor(lab::capture(c,0));
    c.input=lab::Sensor::RGGB10BE;
    const auto be=lab::decode_sensor(lab::capture(c,0));
    for (std::size_t i=0;i<le.pixels.size();++i) check(same(le.pixels[i],be.pixels[i]),"LE and BE scenes match");
}
void formats_test() {
    using lab::Format;
    lab::Config c; c.width=18;c.height=10;c.input=lab::Sensor::RGB24;c.pattern="gradient";
    const auto source=lab::decode_sensor(lab::capture(c,0));
    for (auto f:{Format::RGB24,Format::BGR24,Format::RGBP,Format::GRAY8,Format::I444,Format::I422,Format::NV16,Format::UYVY,Format::I420,Format::NV12,Format::NV21}) {
        const auto encoded=lab::encode(source,f,16,LAB_BT709,LAB_LIMITED);
        check_padding(encoded);
        const auto decoded=lab::decode(encoded);
        check(decoded.pixels.size()==source.pixels.size(),"decoded dimensions");
        if (f==Format::RGB24 || f==Format::BGR24 || f==Format::RGBP)
            for (std::size_t i=0;i<source.pixels.size();++i) check(same(source.pixels[i],decoded.pixels[i]),"lossless RGB packing");
    }
    lab::RgbImage small{2,2,{{255,0,0},{0,0,255},{255,255,255},{0,0,0}}};
    const auto packed=lab::encode(small,Format::UYVY,1,LAB_BT601,LAB_LIMITED);
    check(packed.bytes==std::vector<std::uint8_t>({165,81,175,41,128,235,128,16}),"UYVY known byte order");
    for (auto matrix:{LAB_BT601,LAB_BT709}) for (auto range:{LAB_FULL,LAB_LIMITED}) {
        for (int r=0;r<=255;r+=17) for (int g=0;g<=255;g+=17) for (int b=0;b<=255;b+=17) {
            const LabRgb p={static_cast<std::uint8_t>(r),static_cast<std::uint8_t>(g),static_cast<std::uint8_t>(b)};
            const auto q=lab_yuv_to_rgb(lab_rgb_to_yuv(p,matrix,range),matrix,range);
            near(q.r,r,2,"RGB444 roundtrip R"); near(q.g,g,2,"RGB444 roundtrip G"); near(q.b,b,2,"RGB444 roundtrip B");
        }
    }
}
}

int main(int argc,char **argv) {
    const std::string selected=argc>1 ? argv[1] : "all";
    const std::vector<std::pair<std::string,std::function<void()>>> cases={
        {"stride",stride_test},{"raw10",raw10_test},{"rgb_to_yuv",rgb_to_yuv_test},
        {"yuv_to_rgb",yuv_to_rgb_test},{"average",average_test},{"processing",processing_test},
        {"layout",layout_test},{"pack420",pack420_test},{"demosaic",demosaic_test},{"formats",formats_test}};
    int ran=0,failed=0;
    for (const auto &test:cases) if (selected=="all" || selected==test.first) {
        ++ran;
        try { test.second(); std::cout<<"PASS "<<test.first<<"\n"; }
        catch (const std::exception &e) { ++failed; std::cerr<<"FAIL "<<test.first<<": "<<e.what()<<"\n"; }
    }
    if (!ran) { std::cerr<<"Unknown test group: "<<selected<<"\n"; return 2; }
    std::cout<<ran-failed<<"/"<<ran<<" groups passed\n";
    return failed ? 1 : 0;
}
