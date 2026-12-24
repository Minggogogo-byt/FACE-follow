// EchoEye lesson 02: click-select one face and keep matching it across frames.
// This is a learning tracker. It does not claim identity recognition.
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/videoio.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

struct FacePosition {
    cv::Point center;
    int offset_x;
    int offset_y;
    bool inside;
};

struct AppState {
    bool click_pending = false;
    cv::Point click_point;
};

void on_mouse(int event, int x, int y, int, void* userdata) {
    if (event != cv::EVENT_LBUTTONDOWN) return;
    auto* state = static_cast<AppState*>(userdata);
    state->click_pending = true;
    state->click_point = cv::Point(x, y);
}

FacePosition calculate_position(const cv::Rect& face, int width, int height,
                                double zone_width, double zone_height) {
    const int image_cx = width / 2;
    const int image_cy = height / 2;
    const int face_cx = face.x + face.width / 2;
    const int face_cy = face.y + face.height / 2;
    const int half_zone_width = static_cast<int>(width * zone_width) / 2;
    const int half_zone_height = static_cast<int>(height * zone_height) / 2;
    const int left = image_cx - half_zone_width;
    const int right = image_cx + half_zone_width;
    const int top = image_cy - half_zone_height;
    const int bottom = image_cy + half_zone_height;

    FacePosition result;
    result.center = cv::Point(face_cx, face_cy);
    result.offset_x = face_cx - image_cx;
    result.offset_y = face_cy - image_cy;
    result.inside = face_cx >= left && face_cx <= right &&
                    face_cy >= top && face_cy <= bottom;
    return result;
}

double center_distance(const cv::Rect& a, const cv::Rect& b) {
    cv::Point2f ac(a.x + a.width / 2.0F, a.y + a.height / 2.0F);
    cv::Point2f bc(b.x + b.width / 2.0F, b.y + b.height / 2.0F);
    return cv::norm(ac - bc);
}

// Pick the closest candidate, but reject it if it moved too far or if there is
// a nearly equally good candidate. A rejection is safer than silently changing people.
bool match_target(const std::vector<cv::Rect>& faces, const cv::Rect& previous,
                  cv::Rect& matched) {
    if (faces.empty()) return false;
    std::vector<std::pair<double, cv::Rect>> ranked;
    for (const cv::Rect& face : faces) {
        ranked.emplace_back(center_distance(face, previous), face);
    }
    std::sort(ranked.begin(), ranked.end(),
              [](const auto& left, const auto& right) { return left.first < right.first; });
    const double max_distance = std::max(80.0, previous.width * 1.5);
    if (ranked[0].first > max_distance) return false;
    if (ranked.size() > 1 && ranked[1].first - ranked[0].first < 35.0) return false;
    matched = ranked[0].second;
    return true;
}

int self_test() {
    cv::Rect previous(100, 100, 80, 80), matched;
    if (!match_target({cv::Rect(112, 102, 80, 80), cv::Rect(420, 100, 80, 80)}, previous, matched)) return 1;
    if (matched.x != 112) return 1;
    if (match_target({cv::Rect(400, 100, 80, 80)}, previous, matched)) return 1;
    if (match_target({cv::Rect(112, 102, 80, 80), cv::Rect(115, 104, 80, 80)}, previous, matched)) return 1;
    std::cout << "PASS: click-tracker matching cases\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--self-test") return self_test();
    if (argc < 2) {
        std::cerr << "Usage: echoeye_v02.exe <face-cascade.xml> [camera-index]\n";
        return 1;
    }
    cv::CascadeClassifier detector;
    if (!detector.load(argv[1])) {
        std::cerr << "Cannot load face detector: " << argv[1] << '\n';
        return 1;
    }
    int camera_index = argc > 2 ? std::stoi(argv[2]) : 0;
    cv::VideoCapture camera(camera_index, cv::CAP_DSHOW);
    if (!camera.isOpened()) {
        std::cerr << "Cannot open camera.\n";
        return 1;
    }
    camera.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
    camera.set(cv::CAP_PROP_FRAME_HEIGHT, 720);

    const std::string window = "EchoEye C++ v0.2 - click a face";
    AppState app;
    cv::namedWindow(window);
    cv::setMouseCallback(window, on_mouse, &app);
    cv::Rect target;
    bool has_target = false;
    bool target_lost = false;
    double zone_width = 0.30;
    const double zone_height = 0.30;
    std::cout << "Click a face to select it. Press R to release target, Q to quit.\n";

    cv::Mat frame;
    while (true) {
        if (!camera.read(frame) || frame.empty()) break;
        int width = frame.cols, height = frame.rows;
        cv::Point image_center(width / 2, height / 2);
        int half_w = static_cast<int>(width * zone_width) / 2;
        int half_h = static_cast<int>(height * zone_height) / 2;
        cv::rectangle(frame, cv::Point(image_center.x - half_w, image_center.y - half_h),
                      cv::Point(image_center.x + half_w, image_center.y + half_h),
                      cv::Scalar(255, 190, 30), 2);
        cv::drawMarker(frame, image_center, cv::Scalar(255, 255, 255), cv::MARKER_CROSS, 18, 2);

        cv::Mat gray;
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
        std::vector<cv::Rect> faces;
        detector.detectMultiScale(gray, faces, 1.15, 5, 0, cv::Size(45, 45));

        for (const cv::Rect& face : faces) {
            cv::rectangle(frame, face, cv::Scalar(130, 130, 130), 1);
        }

        if (app.click_pending) {
            app.click_pending = false;
            has_target = false;
            for (const cv::Rect& face : faces) {
                if (face.contains(app.click_point)) {
                    target = face;
                    has_target = true;
                    target_lost = false;
                    break;
                }
            }
        }

        if (has_target) {
            cv::Rect matched;
            if (match_target(faces, target, matched)) {
                target = matched;
                target_lost = false;
            } else {
                target_lost = true;
            }
        }

        if (!has_target) {
            cv::putText(frame, "Click a face to select target", cv::Point(18, 35),
                        cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 210, 255), 2);
        } else if (target_lost) {
            cv::putText(frame, "TARGET LOST - movement paused", cv::Point(18, 35),
                        cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 80, 255), 2);
            cv::rectangle(frame, target, cv::Scalar(0, 80, 255), 2);
        } else {
            FacePosition p = calculate_position(target, width, height, zone_width, zone_height);
            cv::Scalar color = p.inside ? cv::Scalar(40, 210, 80) : cv::Scalar(40, 80, 255);
            cv::rectangle(frame, target, color, 3);
            cv::circle(frame, p.center, 5, color, -1);
            cv::line(frame, image_center, p.center, color, 2);
            cv::putText(frame, "LOCKED TARGET", cv::Point(18, 35),
                        cv::FONT_HERSHEY_SIMPLEX, 0.7, color, 2);
            cv::putText(frame, "offset x=" + std::to_string(p.offset_x) +
                            ", y=" + std::to_string(p.offset_y), cv::Point(18, 65),
                        cv::FONT_HERSHEY_SIMPLEX, 0.65, color, 2);
        }

        cv::imshow(window, frame);
        int key = cv::waitKey(1) & 0xff;
        if (key == 'q' || key == 'Q' || key == 27) break;
        if (key == 'r' || key == 'R') has_target = false;
        if (key == ']') zone_width = std::min(0.80, zone_width + 0.05);
        if (key == '[') zone_width = std::max(0.10, zone_width - 0.05);
    }
    camera.release();
    cv::destroyAllWindows();
    return 0;
}
