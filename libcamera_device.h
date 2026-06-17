#include <iomanip>
#include <iostream>
#include <memory>
#include <thread>

#include <libcamera/libcamera.h>

#include "event_loop.h"
#include "mapped_framebuffer.h"

using namespace libcamera;
using namespace std::chrono_literals;

struct VideoFrame {
    uint8_t *y_plane = nullptr;
    uint8_t *u_plane = nullptr;
    uint8_t *v_plane = nullptr;
    
    uint32_t width = 0;
    uint32_t height = 0;
    
    uint32_t y_stride = 0;
    uint32_t u_stride = 0;
    uint32_t v_stride = 0;
    
    int64_t timestamp = 0;
    
    PixelFormat format;
};


class LibcameraDevice 
{
public:
    LibcameraDevice(uint32_t width, uint32_t height, std::function<void(const VideoFrame&)> callback);
    ~LibcameraDevice();
    static std::unique_ptr<LibcameraDevice> Create(uint32_t width, uint32_t height, std::function<void(const VideoFrame&)> callback);
    int Init();
    int Start();
    void Stop();

private:
    void requestComplete(Request *request);
    void processRequest(Request *request);

    std::unique_ptr<CameraManager> cm_;
    std::unique_ptr<CameraConfiguration> config_;
    std::shared_ptr<Camera> camera_;
    FrameBufferAllocator *allocator_;
    std::vector<std::unique_ptr<Request>> requests_;
    Stream *stream_;

    std::atomic<bool> running_ {false};
    std::function<void(const VideoFrame&)> callback_;
    uint32_t width_;
    uint32_t height_;
};
