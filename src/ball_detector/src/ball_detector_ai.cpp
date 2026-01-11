#include <fstream>
#include <sstream>
#include <iostream>
#include <queue>

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_components/register_node_macro.hpp>

#include <opencv2/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/dnn.hpp>

#include <image_transport/image_transport.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <sensor_msgs/image_encodings.hpp>
#include <onnxruntime_cxx_api.h>

namespace ball_detector 
{
    using namespace cv;
    using namespace std;
    using namespace dnn;

    /// This class represents a detection instance
    struct Result
    {
        /// Starting x point of the bounding box
        double x;

        /// Starting y point of the bounding box
        double y;

        /// Width of the bounding box
        double w;

        /// Height of the bounding box
        double h;

        /// Detected object class index
        int64_t index;

        /// Detected object class name
        std::string name;

        /// Confidence of object detection
        double confidence;
    };

    struct Impl;

    using Array = std::vector<float>;
    /// Shape used by the library
    using Shape = std::vector<int64_t>;

    /// List of detected instances in an image
    using Results = std::vector<Result>;

    /// The YOLO model class that does the detections
    struct YOLOv7
    {
        /// Initialize the YOLOv7 class with the given parameters
        /// @param model_path the path to the ONNX model of YOLOv7
        /// @param cuda_device CUDA device index to use, uses CPU if value is -1
        YOLOv7(const std::string &model_path, int64_t cuda_device = -1);

        /// Get input image size to the model
        /// @return input image size of the model
        int64_t image_size() const;

        /// Run the input through the model and return the detections
        /// @param data pointer to the start of image data in the form of continuous CHW or NCHW
        /// @param shape shape of the input image, can be CHW or NCHW
        /// @return list of list of detection instances, the size of top level vector is N
        std::vector<Results> detect(float *data, Shape shape);

    private:
        std::shared_ptr<Impl> impl;
    };

    const char *class_names[] = {"table", "ball"};


    #ifdef _WIN32   // ORTCHAR_T is wchar_t when _WIN32 is defined.
    #define TO_ONNX_STR(stdStr) std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>>().from_bytes(stdStr).c_str()
    #else
    #define TO_ONNX_STR(stdStr) stdStr.c_str()
    #endif

    Ort::SessionOptions create_options(int64_t cuda_device)
    {
        Ort::SessionOptions options;
        if (cuda_device >= 0) Ort::ThrowOnError(OrtSessionOptionsAppendExecutionProvider_CUDA(options, cuda_device));
        return options;
    }

    struct Impl
    {
        Ort::Env env;
        Ort::SessionOptions options;
        Ort::Session session;

        Impl(const std::string &model_path, int64_t cuda_device)
            : env(ORT_LOGGING_LEVEL_WARNING, "YOLOv7_CXX"),
            options(create_options(cuda_device)),
            session(env, TO_ONNX_STR(model_path), options)
        {
        }
    };

    int64_t elements(const std::vector<int64_t> &shape)
    {
        int64_t target = 1;
        for (auto item : shape) target *= item;
        return target;
    }

    YOLOv7::YOLOv7(const std::string &model_path, int64_t cuda_device)
    {
        impl = std::shared_ptr<Impl>(new Impl(model_path, cuda_device));
    }

    int64_t YOLOv7::image_size() const
    {
        auto info = impl->session.GetInputTypeInfo(0);
        return info.GetTensorTypeAndShapeInfo().GetShape().back();
    }

    std::vector<Results> YOLOv7::detect(float *data, Shape shape)
    {
        if (shape.size() == 3) shape.insert(shape.begin(), 1);
        double iw = shape.at(2), ih = shape.at(3);
        auto memory_info = Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU);
        auto input = Ort::Value::CreateTensor<float>(memory_info, data, elements(shape), shape.data(), shape.size());

        const char *input_names[] = {"images"};
        const char *output_names[] = {"output"};
        auto output = impl->session.Run({}, input_names, &input, 1, output_names, 1);

        std::vector<Results> results(output.size());
        for (size_t i = 0; i < output.size(); ++i)
        {
            shape = output[i].GetTensorTypeAndShapeInfo().GetShape();
            auto ptr = output[i].GetTensorData<float>();

            Results &temp = results[i];
            temp.resize(shape[0]);
            for (auto &d : temp)
            {
                d.x = ptr[1] / iw;
                d.y = ptr[2] / ih;
                d.w = (ptr[3] - ptr[1]) / iw;
                d.h = (ptr[4] - ptr[2]) / ih;
                d.index = ptr[5];
                d.name = class_names[d.index];
                d.confidence = ptr[6];
                ptr += shape[1];
            }
        }
        return results;
    }


    void display_image(cv::Mat image, const std::vector<Result> &detections)
    {
        auto w = image.cols, h = image.rows;

        for (const auto &d : detections)
        {
            auto color = CV_RGB(255, 255, 255);  // CV_RGB(rand() % 256, rand() % 256, rand() % 256)
            auto name = d.name + ":" + std::to_string(int(d.confidence * 100)) + "%";
            cv::rectangle(image, cv::Rect(d.x * w, d.y * h, d.w * w, d.h * h), color);
            cv::putText(image, name, cv::Point(d.x * w, d.y * h), cv::FONT_HERSHEY_DUPLEX, 1, color);
        }

        cv::imshow("YOLOv7 Output", image);
        cv::waitKey(1);
    }

    class BallDetectorAiNode : public rclcpp::Node
    {
        public:
        explicit BallDetectorAiNode(const rclcpp::NodeOptions& options) 
            : rclcpp::Node("ball_detector", options),
            yolo("/home/andre/5G-Auto-Kicker/src/ball_detector/src/ball_detector_model.onnx", 1)
        {
            auto subscription_options = rclcpp::SubscriptionOptions();
            subscription_options.event_callbacks.message_lost_callback =
                [this](rclcpp::QOSMessageLostInfo & info) {
                    std::cout << info.total_count_change << " missing frames detected!!!" << std::endl;
                    frames_missing += info.total_count_change;
                };

            subscription = image_transport::create_subscription(
                this, "/image",
                [this](sensor_msgs::msg::Image::ConstSharedPtr imgmsg) {
                    try {
                        auto img = cv::Mat((int) imgmsg->height,
                                (int) imgmsg->width, CV_8UC3,
                                (void*) imgmsg->data.data(),
                            (int) imgmsg->step);
                        
                        cv::cvtColor(img, img, CV_BGR2RGB);
                        cv::resize(img, img, Size(640, 640));
                        Shape shape = {1, 3, 604, 640};

                        cv::Mat nchw = cv::dnn::blobFromImage(img, 1.0, {}, {}, true) / 255.f;
                        Array array(nchw.ptr<float>(), nchw.ptr<float>() + nchw.total());

                        auto detections = yolo.detect(array.data(), shape);
                        display_image(img, detections[0]);

                        //cv::imshow("asd", img);
                        
                    } catch (const cv_bridge::Exception& e) 
                    {
                        RCLCPP_ERROR_STREAM_THROTTLE(this->get_logger(), *this->get_clock(), 1000, "cv_bridge exception" << e.what());
                        return;
                    }

                    auto const timestamp = 
                            std::chrono::nanoseconds{imgmsg->header.stamp.nanosec} +
                            std::chrono::seconds{imgmsg->header.stamp.sec};

                    auto const diff =
                        std::chrono::duration_cast<std::chrono::microseconds>(
                            timestamp - last_timestamp
                        ).count();

                    auto const mfps = 1000000 / diff;

                    auto const t = timestamp.count();

                    RCLCPP_INFO_STREAM_THROTTLE(this->get_logger(), *this->get_clock(), 1000, "Timestamp " << t << " Got frame diff " << diff << " mfps: " << mfps);

                    last_timestamp = timestamp;
                    frame_complete++;
                }, "raw", rmw_qos_profile_default, subscription_options
            );
        }

        ~BallDetectorAiNode()
        {
        std::cout << "Missed " << frames_missing << "/" << frame_complete << " frames" << std::endl;
        }

        private:
            image_transport::Subscriber subscription;
            int64_t last_frame_id{-1};
            int64_t frames_missing{0};
            int64_t frame_complete{0};
            std::chrono::nanoseconds last_timestamp{0};
            std::deque<uint64_t> diffs{};

            YOLOv7 yolo;
    };
}

RCLCPP_COMPONENTS_REGISTER_NODE(ball_detector::BallDetectorAiNode)
