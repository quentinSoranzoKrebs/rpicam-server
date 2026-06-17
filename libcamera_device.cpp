#include "libcamera_device.h"

using namespace libcamera;

LibcameraDevice::LibcameraDevice(uint32_t width, uint32_t height, std::function<void(const VideoFrame&)> callback) : width_(width), height_(height), callback_(callback) {}

LibcameraDevice::~LibcameraDevice() {
	camera_->stop();
	allocator_->free(stream_);
	delete allocator_;
	camera_->release();
	camera_.reset();
	cm_->stop();
}

std::unique_ptr<LibcameraDevice> LibcameraDevice::Create(uint32_t width, uint32_t height, std::function<void(const VideoFrame&)> callback) {
    auto obj = std::make_unique<LibcameraDevice>(
        width,
        height,
        callback
    );

    if (obj->Init())
        return nullptr;

    return obj;
}

int LibcameraDevice::Init() {
    cm_ = std::make_unique<CameraManager>();
    cm_->start();

    if (cm_->cameras().empty()) {
		cm_->stop();
		return 0;
	};

    std::string cameraId = cm_->cameras()[0]->id();
	camera_ = cm_->get(cameraId);
	camera_->acquire();

    config_ =
		camera_->generateConfiguration( { StreamRole::Viewfinder } );

    StreamConfiguration &streamConfig = config_->at(0);

    streamConfig.pixelFormat = libcamera::formats::YUV420;
    streamConfig.size.width = width_; //4096
	streamConfig.size.height = height_; //2560

	/*int ret = camera_->configure(config_.get());
	if (ret) {
		return 1;
	}*/
    
    config_->validate();

    camera_->configure(config_.get());
	
    allocator_ = new FrameBufferAllocator(camera_);
	for (StreamConfiguration &cfg : *config_) {
		int ret = allocator_->allocate(cfg.stream());
		if (ret < 0) {
			std::cerr << "Can't allocate buffers" << std::endl;
			return 1;
		}

		size_t allocated = allocator_->buffers(cfg.stream()).size();
		std::cout << "Allocated " << allocated << " buffers for stream" << std::endl;
	}

	stream_ = streamConfig.stream();
	const std::vector<std::unique_ptr<FrameBuffer>> &buffers = allocator_->buffers(stream_);
    //std::vector<std::unique_ptr<Request>> requests;
	for (unsigned int i = 0; i < buffers.size(); ++i) {
		std::unique_ptr<Request> request = camera_->createRequest();
		if (!request)
		{
			std::cerr << "Can't create request" << std::endl;
			return 1;
		}

		const std::unique_ptr<FrameBuffer> &buffer = buffers[i];
		int ret = request->addBuffer(stream_, buffer.get());
		if (ret < 0)
		{
			std::cerr << "Can't set buffer for request"
				  << std::endl;
			return 1;
		}

		ControlList &controls = request->controls();
		//controls.set(controls::Brightness, 0.5);

		requests_.push_back(std::move(request));
	}

    //camera_->requestCompleted.connect(requestComplete);
    camera_->requestCompleted.connect(
        this,
        &LibcameraDevice::requestComplete
    );
    return 0;
}

int LibcameraDevice::Start() {
   	running_ = true;
    camera_->start();
	for (std::unique_ptr<Request> &request : requests_) {
		request.get()->reuse(Request::ReuseBuffers);
        camera_->queueRequest(request.get());
    }
    return 0;
}

void LibcameraDevice::Stop() {
	running_ = false;
    camera_->stop();
	//allocator_->free(stream_);
	//delete allocator_;
	//camera_->release();
	//camera_.reset();
	//cm_->stop();
}

void LibcameraDevice::requestComplete(Request *request)
{
	if (request->status() == Request::RequestCancelled)
		return;

	//loop.callLater(std::bind(&LibcameraDevice::processRequest, this, request));
    processRequest(request);
}

void LibcameraDevice::processRequest(Request *request)
{
	std::cout << std::endl
		  << "Request completed: " << request->toString() << std::endl;

	const ControlList &requestMetadata = request->metadata();
	/*for (const auto &ctrl : requestMetadata) {
		const ControlId *id = controls::controls.at(ctrl.first);
		const ControlValue &value = ctrl.second;

		std::cout << "\t" << id->name() << " = " << value.toString()
			  << std::endl;
	}*/

	const Request::BufferMap &buffers = request->buffers();
	for (auto bufferPair : buffers) {
        const Stream *stream = bufferPair.first;
		FrameBuffer *buffer = bufferPair.second;
		const FrameMetadata &metadata = buffer->metadata();

		/* std::cout << " seq: " << std::setw(6) << std::setfill('0') << metadata.sequence
		*	  << " timestamp: " << metadata.timestamp
		*	  << " bytesused: ";
        */

		unsigned int nplane = 0;
		for (const FrameMetadata::Plane &plane : metadata.planes())
		{
			std::cout << plane.bytesused;
			if (++nplane < metadata.planes().size())
				std::cout << "/";
		}

		std::cout << std::endl;

        auto cfg = stream->configuration();
        unsigned int width = cfg.size.width;
        unsigned int height = cfg.size.height;
        unsigned int stride = cfg.stride;

        libcamera::MappedFrameBuffer mappedBuffer(buffer, MappedFrameBuffer::MapFlag::Read);
        const std::vector<libcamera::Span<uint8_t>> mem = mappedBuffer.planes();
        
        VideoFrame frame;
        frame.y_plane = mem[0].data();
        frame.u_plane = mem.size() > 1 ? mem[1].data() : nullptr;
        frame.v_plane = mem.size() > 2 ? mem[2].data() : nullptr;
        frame.width = cfg.size.width;
        frame.height = cfg.size.height;
        frame.y_stride = cfg.stride;
        frame.u_stride = cfg.stride / 2;
        frame.v_stride = cfg.stride / 2;
        frame.timestamp = buffer->metadata().timestamp;
        frame.format = cfg.pixelFormat;

        callback_(frame);
        if (!running_)
            return;
	}

	request->reuse(Request::ReuseBuffers);
	camera_->queueRequest(request);
}
