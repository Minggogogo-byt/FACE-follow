// EchoEye lesson 01: face position and a dead zone.
// No motors are controlled. No camera frames are saved.
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/videoio.hpp>

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

// First lesson: read this function before reading the camera code.
// Image coordinates increase to the right (x) and downwards (y).
struct FacePosition {
    cv::Point center;
    int offset_x;
    int offset_y;
    bool inside;
};

FacePosition calculate_position(const cv::Rect& face, int width, int height,
                                double zone_width, double zone_height) {
    int image_cx = width / 2;
    int image_cy = height / 2;
    int face_cx = face.x + face.width / 2;
    int face_cy = face.y + face.height / 2;

    int half_zone_width = static_cast<int>(width * zone_width) / 2;
    int half_zone_height = static_cast<int>(height * zone_height) / 2;
    int left = image_cx - half_zone_width;
    int right = image_cx + half_zone_width;
    int top = image_cy - half_zone_height;
    int bottom = image_cy + half_zone_height;

    FacePosition result;
    result.center = cv::Point(face_cx, face_cy);
    result.offset_x = face_cx - image_cx;
    result.offset_y = face_cy - image_cy;
    result.inside = face_cx >= left && face_cx <= right &&
                    face_cy >= top && face_cy <= bottom;
    return result;
}

// Checks geometry without opening the camera, including exact zone boundaries.
int self_test() {
    struct TestCase { cv::Rect face; int x; int y; bool inside; };
    std::vector<TestCase> cases = {
        {cv::Rect(600, 320, 80, 80), 0, 0, true},
        {cv::Rect(760, 260, 80, 80), 160, -60, true},
        {cv::Rect(408, 212, 80, 80), -192, -108, true},
        {cv::Rect(407, 212, 80, 80), -193, -108, false},
        {cv::Rect(792, 428, 80, 80), 192, 108, true},
        {cv::Rect(792, 429, 80, 80), 192, 109, false}
    };
    for (const TestCase& test : cases) {
        FacePosition p = calculate_position(test.face, 1280, 720, 0.30, 0.30);
        if (p.offset_x != test.x || p.offset_y != test.y || p.inside != test.inside) {
            std::cerr << "FAIL: geometry test\n";
            return 1;
        }
    }
    FacePosition small = calculate_position(cv::Rect(340, 180, 80, 80),
                                            640, 480, 0.30, 0.30);
    if (small.offset_x != 60 || small.offset_y != -20 || !small.inside) return 1;
    std::cout << "PASS: 7 geometry cases\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--self-test") return self_test();
    if (argc < 2) {
        std::cerr << "Usage: echoeye.exe <face-cascade.xml> [camera-index]\n";
        return 1;
    }

    try {
        cv::CascadeClassifier detector;
        if (!detector.load(argv[1])) {
            std::cerr << "Cannot load face detector: " << argv[1] << '\n';
            return 1;
        }
        // A blank frame must not produce a face. Can run without camera access.
        if (argc > 2 && std::string(argv[2]) == "--check-detector") {
            cv::Mat blank = cv::Mat::zeros(480, 640, CV_8UC1);
            std::vector<cv::Rect> faces;
            detector.detectMultiScale(blank, faces, 1.15, 5, 0, cv::Size(45, 45));
            if (!faces.empty()) return 1;
            std::cout << "PASS: detector loaded, blank frame has no faces\n";
            return 0;
        }
        int camera_index = argc > 2 ? std::stoi(argv[2]) : 0;
        cv::VideoCapture camera(camera_index, cv::CAP_DSHOW);
        if (!camera.isOpened()) {
            std::cerr << "Cannot open camera. Close other camera apps or try another index.\n";
            return 1;
        }
        camera.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
        camera.set(cv::CAP_PROP_FRAME_HEIGHT, 720);
        double zone_width = 0.30;
        const double zone_height = 0.30;
        const std::string window = "EchoEye C++ - face and dead zone";
        cv::namedWindow(window);
        std::cout << "[ / ]: change zone width. Q or Esc: quit.\n";

        cv::Mat frame;
        while (true) {
            if (!camera.read(frame) || frame.empty()) {
                std::cerr << "Camera frame read failed\n";
                return 1;
            }
            // Always use the actual frame size, even if the camera ignored 1280x720.
            int width = frame.cols;
            int height = frame.rows;
            cv::Point image_center(width / 2, height / 2);
            int half_width = static_cast<int>(width * zone_width) / 2;
            int half_height = static_cast<int>(height * zone_height) / 2;
            cv::Point zone_top_left(image_center.x - half_width, image_center.y - half_height);
            cv::Point zone_bottom_right(image_center.x + half_width, image_center.y + half_height);

            cv::Mat gray;
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            std::vector<cv::Rect> faces;
            detector.detectMultiScale(gray, faces, 1.15, 5, 0, cv::Size(45, 45));

            cv::rectangle(frame, zone_top_left, zone_bottom_right, cv::Scalar(255, 190, 30), 2);
            cv::drawMarker(frame, image_center, cv::Scalar(255, 255, 255), cv::MARKER_CROSS, 18, 2);
            std::string zone_label = "Dead zone: " + std::to_string(static_cast<int>(zone_width * 100 + 0.5)) + "% W x 30% H";
            cv::putText(frame, zone_label, cv::Point(18, 30), cv::FONT_HERSHEY_SIMPLEX, 0.65, cv::Scalar(255, 190, 30), 2);

            if (faces.empty()) {
                cv::putText(frame, "No frontal face detected", cv::Point(18, 62), cv::FONT_HERSHEY_SIMPLEX, 0.65, cv::Scalar(40, 80, 255), 2);
            } else {
                // Use a plain loop: select the largest face, without assuming identity.
                cv::Rect selected_face = faces[0];
                for (const cv::Rect& face : faces) {
                    if (face.area() > selected_face.area()) selected_face = face;
                }
                FacePosition p = calculate_position(selected_face, width, height, zone_width, zone_height);
                cv::Scalar color = p.inside ? cv::Scalar(40, 210, 80) : cv::Scalar(40, 80, 255);
                cv::rectangle(frame, selected_face, color, 2);
                cv::circle(frame, p.center, 5, color, -1);
                cv::line(frame, image_center, p.center, color, 2);
                std::string status = p.inside ? "INSIDE - hold" : "OUTSIDE - would move";
                cv::putText(frame, status, cv::Point(18, 62), cv::FONT_HERSHEY_SIMPLEX, 0.65, color, 2);
                std::string offset_label = "offset x=" + std::to_string(p.offset_x) + ", y=" + std::to_string(p.offset_y);
                cv::putText(frame, offset_label, cv::Point(18, 92), cv::FONT_HERSHEY_SIMPLEX, 0.65, color, 2);
                std::string center_label = "face center x=" + std::to_string(p.center.x) + ", y=" + std::to_string(p.center.y);
                cv::putText(frame, center_label, cv::Point(18, 122), cv::FONT_HERSHEY_SIMPLEX, 0.65, color, 2);
            }
            cv::imshow(window, frame);
            int key = cv::waitKey(1) & 0xff;
            if (key == 'q' || key == 'Q' || key == 27 || cv::getWindowProperty(window, cv::WND_PROP_VISIBLE) < 1) break;
            if (key == ']') zone_width = std::min(0.80, zone_width + 0.05);
            if (key == '[') zone_width = std::max(0.10, zone_width - 0.05);
        }
        camera.release();
        cv::destroyAllWindows();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
