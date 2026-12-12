kkkkkkkj #include "Utils/LensDistortion.hpp"
#include <cstring>

    namespace Utils {

    void LensDistortion::Init(int width, int height, const Core::CameraCalibration& calib) {
        cv::Mat cameraMatrix = (cv::Mat_<double>(3, 3) << calib.fx, 0, calib.cx, 0, calib.fy, calib.cy, 0, 0, 1);
        cv::Mat distCoeffs = (cv::Mat_<double>(4, 1) << calib.k1, calib.k2, calib.p1, calib.p2);

        // Precompute unwarping maps
        cv::initUndistortRectifyMap(cameraMatrix, distCoeffs, cv::Mat(), cameraMatrix, cv::Size(width, height),
                                    CV_16SC2, m_map1, m_map2);
    }

    void LensDistortion::UndistortFrame(std::shared_ptr<Core::CameraFrame> frame) {
        if (!frame || !frame->data || m_map1.empty()) return;

        // Wrap the incoming raw buffer (Zero-copy)
        cv::Mat raw_mat(frame->height, frame->width, CV_8UC3, frame->data->data(), frame->stride);

        // Create a temporary matrix to hold the straightened pixels
        cv::Mat undistorted_mat;

        // Apply remap
        cv::remap(raw_mat, undistorted_mat, m_map1, m_map2, cv::INTER_LINEAR);

        // Copy the straightened pixels back into raw data vector
        std::memcpy(frame->data->data(), undistorted_mat.data, frame->data->size());
    }

}  // namespace Utils