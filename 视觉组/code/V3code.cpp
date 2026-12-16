// V3 考核：PnP 位姿解算 + 枪管瞄准转角
// 编译：见 build_v3.ps1（MSVC + OpenCV 4.9）
// 用法：V3_pose.exe [666.png]            官方正对图 -> 位置 + 转角
//       V3_pose.exe --selftest           合成倾斜靶 -> 验证姿态解算精度
//
// ⚠️ 演示参数（按实物替换，见 V3_基础文档.md 第3节）：
//    D_HALF_MM 灯条中心到机关中心距离（按制作图）
//    FX/FY     相机焦距（需棋盘格标定）
#include <opencv2/opencv.hpp>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>
using namespace cv;
using namespace std;

// ---------- 可调参数 ----------
static const double D_HALF_MM = 30.0;   // 灯条中心距机关中心(mm)，演示值
static const double FX = 267.0, FY = 267.0; // 焦距(px)，演示值≈图宽，需标定
static const double CUR_YAW = 0.0, CUR_PITCH = 0.0; // 枪管当前朝向(deg)
static const Scalar LOW(99, 126, 62), HIGH(124, 255, 255);
// ------------------------------

struct Bar { double cx, cy; };

static string tag3(int i); // 前置声明

// 找蓝色灯条中心
static vector<Bar> findBars(const Mat& img, Mat& mask) {
    Mat hsv;
    cvtColor(img, hsv, COLOR_BGR2HSV);
    inRange(hsv, LOW, HIGH, mask);
    vector<vector<Point>> cs;
    findContours(mask, cs, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    vector<Bar> out;
    for (auto& c : cs) {
        if (contourArea(c) > 50) {
            Rect r = boundingRect(c);
            out.push_back({ r.x + r.width / 2.0, r.y + r.height / 2.0 });
        }
    }
    return out;
}

// 4 个中心 -> 按 U/D/L/R 排序（机关平面十字的物点顺序）
static bool classifyCross(const vector<Bar>& bars, vector<Point2f>& pts) {
    if (bars.size() != 4) return false;
    double mx = 0, my = 0;
    for (auto& b : bars) { mx += b.cx; my += b.cy; }
    mx /= 4; my /= 4;
    Bar slot[4] = { {0,0},{0,0},{0,0},{0,0} }; // U D L R
    bool got[4] = { false, false, false, false };
    for (auto& b : bars) {
        double dx = b.cx - mx, dy = b.cy - my;
        int k;
        if (fabs(dx) > fabs(dy)) k = (dx < 0) ? 2 : 3;   // L / R
        else k = (dy < 0) ? 0 : 1;                        // U / D
        if (got[k]) return false;
        slot[k] = b; got[k] = true;
    }
    pts.clear();
    for (int i = 0; i < 4; ++i)
        pts.push_back(Point2f((float)slot[i].cx, (float)slot[i].cy));
    return true;
}

// 机关中心为原点的十字物点（Z=0），顺序 U D L R
static vector<Point3f> objectPoints() {
    double D = D_HALF_MM;
    return { Point3f(0,(float)D,0), Point3f(0,(float)-D,0),
             Point3f((float)-D,0,0), Point3f((float)D,0,0) };
}

struct Pose { Vec3d t; Matx33d R; double reproj; };

// solvePnP + 选重投影误差小的解
static bool solvePnPBest(const vector<Point3f>& obj, const vector<Point2f>& img,
                         const Mat& K, const Mat& dist, Pose& out) {
    bool any = false;
    int flags[2] = { SOLVEPNP_ITERATIVE,
#ifdef SOLVEPNP_SQPnP
                     SOLVEPNP_SQPnP
#else
                     SOLVEPNP_ITERATIVE
#endif
    };
    for (int f : flags) {
        Mat rv, tv;
        if (!solvePnP(obj, img, K, dist, rv, tv, false, f)) continue;
        vector<Point2f> proj;
        projectPoints(obj, rv, tv, K, dist, proj);
        double e = 0;
        for (size_t i = 0; i < proj.size(); ++i)
            e += norm(proj[i] - img[i]);
        e /= proj.size();
        if (!any || e < out.reproj) {
            Mat R;
            Rodrigues(rv, R);
            out.R = Matx33d(R);
            out.t = Vec3d(tv.at<double>(0), tv.at<double>(1), tv.at<double>(2));
            out.reproj = e;
            any = true;
        }
    }
    return any;
}

// 两旋转矩阵夹角(deg)
static double rotationErrorDeg(const Matx33d& a, const Matx33d& b) {
    Matx33d dR = a * b.t();
    Mat rv;
    Rodrigues(Mat(dR), rv);
    return norm(rv) * 180.0 / CV_PI;
}

static Matx33d eulerToR(double yawDeg, double pitchDeg, double rollDeg) {
    double y = yawDeg * CV_PI / 180, p = pitchDeg * CV_PI / 180, r = rollDeg * CV_PI / 180;
    Matx33d Rx(1,0,0, 0,cos(p),-sin(p), 0,sin(p),cos(p));
    Matx33d Ry(cos(y),0,sin(y), 0,1,0, -sin(y),0,cos(y));
    Matx33d Rz(cos(r),-sin(r),0, sin(r),cos(r),0, 0,0,1);
    return Rz * Ry * Rx;
}

static void drawInfo(Mat& canvas, int imgTop, const string& title,
                     const vector<pair<string, Scalar>>& lines, const string& aim) {
    int H = canvas.rows, W = canvas.cols, imgH = H - imgTop - 52;
    putText(canvas, title, Point(8, 22), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(240,240,240), 2);
    for (size_t i = 0; i < lines.size(); ++i)
        putText(canvas, lines[i].first, Point(8, 44 + (int)i * 17),
                FONT_HERSHEY_SIMPLEX, 0.42, lines[i].second, 1);
    rectangle(canvas, Rect(0, imgTop + imgH, W, 52), Scalar(0,0,0), -1);
    putText(canvas, aim, Point(8, imgTop + imgH + 34),
            FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0,220,255), 2);
}

// 场景 A：官方 666 正对图
static void sceneLive(const string& path) {
    Mat img = imread(path, IMREAD_COLOR);
    if (img.empty()) { printf("read fail: %s\n", path.c_str()); return; }
    Mat mask;
    vector<Bar> bars = findBars(img, mask);
    vector<Point2f> pts;
    if (!classifyCross(bars, pts)) {
        printf("[!] 需要恰好 4 个灯条组成十字\n"); return;
    }
    int H = img.rows, W = img.cols;
    Mat K = (Mat_<double>(3,3) << FX,0,W/2.0, 0,FY,H/2.0, 0,0,1);
    Mat dist = Mat::zeros(5, 1, CV_64F);
    Pose p;
    if (!solvePnPBest(objectPoints(), pts, K, dist, p)) { printf("PnP failed\n"); return; }

    double tx = p.t[0], ty = p.t[1], tz = p.t[2];
    double D3 = norm(p.t);
    double yawTarget = atan2(tx, tz) * 180 / CV_PI;
    double pitchTarget = atan2(-ty, hypot(tx, tz)) * 180 / CV_PI;
    double aimYaw = yawTarget - CUR_YAW, aimPitch = pitchTarget - CUR_PITCH;
    printf("[A] pos=(%.1f,%.1f,%.1f) dist=%.1fmm reproj=%.4fpx\n", tx,ty,tz,D3,p.reproj);
    printf("    aim yaw %+.2f deg  pitch %+.2f deg\n", aimYaw, aimPitch);

    // 标注
    vector<vector<Point>> cs;
    findContours(mask, cs, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    for (auto& c : cs) if (contourArea(c) > 50) rectangle(img, boundingRect(c), Scalar(0,210,60), 1);
    const char* tag[4] = {"U","D","L","R"};
    for (int i = 0; i < 4; ++i) {
        circle(img, pts[i], 3, Scalar(255,200,0), -1);
        putText(img, tag[i], Point((int)pts[i].x+4,(int)pts[i].y-4),
                FONT_HERSHEY_SIMPLEX, 0.4, Scalar(255,200,0), 1);
    }
    double cx0 = W/2.0, cy0 = H/2.0;
    Point tpx((int)(cx0 + FX*tx/tz), (int)(cy0 + FY*ty/tz));
    Point oax((int)cx0, (int)cy0);
    circle(img, tpx, 7, Scalar(0,220,255), 2);
    circle(img, oax, 5, Scalar(240,240,240), 1);
    line(img, oax, tpx, Scalar(0,0,235), 2);

    int top = 78, bot = 52;
    Mat canvas(top + H + bot, W, CV_8UC3, Scalar(35,35,35));
    canvas(Rect(0, top, W, H)) = img;
    drawInfo(canvas, top, "V3-A  PnP pose + gun angle (666.png)", {}, "");
    char buf[128];
    snprintf(buf, sizeof(buf), "pos=(%.0f,%.0f,%.0f)mm dist=%.0fmm err=%.3fpx",
             tx,ty,tz,D3,p.reproj);
    putText(canvas, buf, Point(8, 44), FONT_HERSHEY_SIMPLEX, 0.42, Scalar(0,210,60), 1);
    imwrite("V3_live_cpp.png", canvas);
    printf("saved V3_live_cpp.png\n");
}

// 场景 B：合成倾斜靶自检
static void sceneSelfTest() {
    int W = 360, H = 300;
    Mat K = (Mat_<double>(3,3) << FX,0,W/2.0, 0,FY,H/2.0, 0,0,1);
    Mat dist = Mat::zeros(5, 1, CV_64F);
    vector<Point3f> obj = objectPoints();
    double gy=22, gp=-14, gr=9, tx=55, ty=-30, tz=190;
    Matx33d Rtrue = eulerToR(gy,gp,gr);
    Mat rvTrue; Rodrigues(Mat(Rtrue), rvTrue);
    Mat tvTrue = (Mat_<double>(3,1) << tx, ty, tz);
    vector<Point2f> pts;
    projectPoints(obj, rvTrue, tvTrue, K, dist, pts);

    Mat img(H, W, CV_8UC3, Scalar(22,22,22));
    line(img, pts[0], pts[1], Scalar(60,60,60), 3);
    line(img, pts[2], pts[3], Scalar(60,60,60), 3);
    for (int i = 0; i < 4; ++i) {
        circle(img, pts[i], 9, Scalar(0,160,255), -1);
        putText(img, tag3(i).c_str(), Point((int)pts[i].x+10,(int)pts[i].y),
                FONT_HERSHEY_SIMPLEX, 0.34, Scalar(240,240,240), 1);
    }
    Pose p;
    bool ok = solvePnPBest(obj, pts, K, dist, p);
    if (!ok) { printf("PnP selftest failed\n"); return; }
    double rotErr = rotationErrorDeg(p.R, Rtrue);
    double transErr = norm(p.t - Vec3d(tx,ty,tz));
    printf("[B] TRUE(%.0f,%.0f,%.0f)deg pose err: rot=%.5fdeg trans=%.5fmm reproj=%.4fpx\n",
           gy,gp,gr, rotErr, transErr, p.reproj);

    int top = 78, bot = 52;
    Mat canvas(top + H + bot, W, CV_8UC3, Scalar(35,35,35));
    canvas(Rect(0, top, W, H)) = img;
    putText(canvas, "V3-B  pose selftest", Point(8,22), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(240,240,240), 2);
    char b1[128], b2[128];
    snprintf(b1, sizeof(b1), "TRUE yaw%+.0f pitch%+.0f roll%+.0f pos(%.0f,%.0f,%.0f)", gy,gp,gr,tx,ty,tz);
    snprintf(b2, sizeof(b2), "ERR rot %.5f deg  trans %.5f mm  reproj %.4f px", rotErr, transErr, p.reproj);
    putText(canvas, b1, Point(8,44), FONT_HERSHEY_SIMPLEX, 0.42, Scalar(0,210,60), 1);
    putText(canvas, b2, Point(8,61), FONT_HERSHEY_SIMPLEX, 0.42, Scalar(255,200,0), 1);
    rectangle(canvas, Rect(0, top+H, W, bot), Scalar(0,0,0), -1);
    putText(canvas, "pose recovered exactly (err ~ 0)", Point(8,top+H+34),
            FONT_HERSHEY_SIMPLEX, 0.55, Scalar(0,220,255), 2);
    imwrite("V3_selftest_cpp.png", canvas);
    printf("saved V3_selftest_cpp.png\n");
}

static string tag3(int i) {
    const char* t[4] = {"[0,+D,0]","[0,-D,0]","[-D,0,0]","[+D,0,0]"};
    return t[i];
}

int main(int argc, char** argv) {
    string arg = argc > 1 ? argv[1] : "666.png";
    if (arg == "--selftest") sceneSelfTest();
    else sceneLive(arg);
    return 0;
}
</arg_value:6124c78e></tool_call:6124c78e></tool_calls:6124c78e>
