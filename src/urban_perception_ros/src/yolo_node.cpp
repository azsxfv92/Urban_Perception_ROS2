#include <chrono>
#include <memory>
#include <string>
#include <thread>

//ROS2 C++ client library
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
// convertor ROS image to OpenCV image
#include "cv_bridge/cv_bridge.h"
#include "urban_perception_ros/SafeQueue.h"
#include "urban_perception_ros/Yolov5Detector.h"

using std::placeholders::_1;


class YoloNode : public rclcpp::Node{
public: 
    YoloNode() : Node("Yolo_detector_node"), frame_queue_(10){
        this->declare_parameter("engine_path", "/workspace/yolov5s_FP16.engine");
        std::string engine_path = this->get_parameter("engine_path").as_string();
    

        //load engine
        // RCLCPP_INFO print log including time, name of node
        RCLCPP_INFO(this->get_logger(),"Loading Engine: %s", engine_path.c_str());
        if(!detector_.loadEngine(engine_path)){
            RCLCPP_ERROR(this->get_logger(), "Failed to Load Engine");
            rclcpp::shutdown();
        }
        RCLCPP_INFO(this->get_logger(), "Engine Loadded Successfully");

        // if get a message, image_callback funtion will be called
        // if unprocessed messages is more than 10, ignore messages before 10
        sub_image_ = this->create_subscription<sensor_msgs::msg::Image>(
            "image_raw", 10, std::bind(&YoloNode::image_callback, this, _1));
        
        //create publisher and the topic name is "Yolo_result"
        pub_image_= this->create_publisher<sensor_msgs::msg::Image>("Yolo_result", 10);

        // create a thread for inference
        inference_thread_ = std::thread(&YoloNode::inference_loop, this);
    }
    ~YoloNode()
    {
        if(inference_thread_.joinable()) inference_thread_.join();
    }

private:

    // it's called when camera data come
    void image_callback(const sensor_msgs::msg::Image::SharedPtr msg){
        try{
            cv::Mat frame = cv_bridge::toCvCopy(msg, "bgr8")->image;
            //if more than 5 images are stacked in queue, drop the oldest image to keep recency
            if(!frame_queue_.try_push(frame)){
                cv::Mat dummy;
                frame_queue_.try_pop(dummy);
                frame_queue_.try_push(frame);
            }
        } catch(cv_bridge::Exception& e){
            RCLCPP_ERROR(this->get_logger(), "cv_bridge exception: %s", e.what());
        }
    }

    void inference_loop(){
        cv::Mat frame = frame_queue_.pop();
        std::vector<Detection> result;
        //rclcpp is always true untill enter ctrl+c
        while(rclcpp::ok()){
            // pop the image from queue
            if(!frame_queue_.try_pop(frame)){
                // delay 1ms for reducing CPU usage
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }
            auto start = std::chrono::high_resolution_clock::now();
            result.clear();
            result = detector_.detect(frame);
            for(const auto& det : result){
                cv::rectangle(frame, det.box, cv::Scalar(0,255,0), 2);
                std::string label = std::to_string(det.classID) + ": " + std::to_string(det.confi).substr(0,4);
                cv::putText(frame, label, cv::Point(det.box.x, det.box.y-5), 
                            cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0,255,0),2);
            }
            
            auto end = std::chrono::high_resolution_clock::now();
            double latency = std::chrono::duration<double, std::milli>(end-start).count();

            RCLCPP_INFO(this->get_logger(), "Inference done. Latency : %.2f ms", latency);
            sensor_msgs::msg::Image::SharedPtr out_msg = cv_bridge::CvImage(
                std_msgs::msg::Header(), "bgr8", frame).toImageMsg();
            pub_image_->publish(*out_msg);
            
        }
    }
    //subscriber object
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr sub_image_;
    //publisher to send result
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr pub_image_;
    //yolo engine object
    Yolov5Detector detector_;
    // queue for data shareing between threads
    SafeQueue<cv::Mat> frame_queue_;
    //thread for inference
    std::thread inference_thread_;
};

int main(int argc, char * argv[]){
    // ROS 2 communication init
    rclcpp::init(argc, argv);
    // create node and run
    rclcpp::spin(std::make_shared<YoloNode>());

    rclcpp::shutdown();
    return 0;
}