#include "viewer_rx.h"
#include <cassert>
int main(){
    using namespace desktop;
    Image image;
    uint8_t rgb[]={255,0,0,255,0,0,255,255};
    kp::Frame frame{rgb,1,2,0,1};
    assert(!image.fill(frame));
    frame.y1=2;
    assert(image.fill(frame));
    assert(image.pixels==std::vector<uint8_t>({0,0,255,255,255,0,0,255}));
    assert(image.w==1 && image.h==2);
    assert(loss(R"({"banks":110747,"stream_dropped":66066})")=="37.4%");
    assert(loss("{}")=="-");
    assert(band[5]==5843);
    std::string status=R"({"usb3":true,"banks":43,"rx_error":"","aspect":"4:3"})";
    assert(field(status,"banks")=="43" && field(status,"usb3")=="true");
    assert(field(status,"rx_error").empty() && field(status,"aspect")=="4:3");
    assert(field(status,"missing")=="-");
}
