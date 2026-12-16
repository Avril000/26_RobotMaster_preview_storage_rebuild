#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>

using namespace cv;
using namespace std;

vector<vector<int>> myColors{
    {99, 126, 62, 124, 255, 255}    // Blue 蓝色灯条（666/555 两张状态图合并实测）
};

// 一条亮条（灯管）
struct Bar {
    Point center;      // 亮条中心
    Rect  rect;        // 外接框
    bool  horizontal;  // 宽>=高 = 横条（左右灯条），否则竖条（上下灯条）
    float len;         // 长边尺寸，作为分组距离的标尺
};

// 一个能量机关（由若干亮条聚成的一组）
struct Target {
    Point  center;     // 机关中心（组内亮条重心均值）
    Rect   box;        // 外包框
    string state;      // TO_BE_ACTIVATED / ACTIVATED / UNCERTAIN
    int    nH, nV;     // 横条数 / 竖条数
};

// ---------- 1. 找亮条：把 mask 里的每根灯条都找出来 ----------
vector<Bar> findBars(const Mat& mask, Mat& img)
{
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    findContours(mask, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    vector<Bar> bars;
    for (size_t i = 0; i < contours.size(); i++) {
        if (contourArea(contours[i]) <= 50) continue;    // 实测灯条 96~119，50 挡噪点

        float peri = (float)arcLength(contours[i], true);   // cast：避免 C4244 double->float 警告
        vector<Point> poly;
        approxPolyDP(contours[i], poly, 0.02 * peri, true);
        Rect r = boundingRect(poly);

        Bar b;
        b.rect = r;
        b.center = Point(r.x + r.width / 2, r.y + r.height / 2);
        b.horizontal = (r.width >= r.height);
        b.len = (float)max(r.width, r.height);
        bars.push_back(b);

        drawContours(img, contours, (int)i, Scalar(255, 0, 255), 2);
        rectangle(img, r.tl(), r.br(), Scalar(0, 255, 0), 3);
    }
    return bars;
}

// ---------- 2. 并查集（分组用） ----------
int findRoot(vector<int>& parent, int x)
{
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

void unite(vector<int>& parent, int a, int b)
{
    a = findRoot(parent, a);
    b = findRoot(parent, b);
    if (a != b) parent[a] = b;
}

// ---------- 3. 把亮条按空间距离聚成「机关」 ----------
// 同一个机关的灯条互相距离在 3 倍条长以内
// （官方图实测：左右条距 47px、条长 17px，比值 ≈ 2.8，取 3.0 留余量）
// 阈值跟着条长走，图放大/缩小都自适应
vector<vector<int>> groupBars(const vector<Bar>& bars, float ratio = 3.0f)
{
    int n = (int)bars.size();
    vector<int> parent(n);
    for (int i = 0; i < n; i++) parent[i] = i;

    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            double dx = bars[i].center.x - bars[j].center.x;
            double dy = bars[i].center.y - bars[j].center.y;
            double dist = sqrt(dx * dx + dy * dy);
            double limit = ratio * (bars[i].len + bars[j].len) / 2.0;
            if (dist <= limit) unite(parent, i, j);
        }
    }

    vector<vector<int>> groups;
    for (int i = 0; i < n; i++) {
        bool placed = false;
        for (size_t g = 0; g < groups.size(); g++) {
            if (findRoot(parent, groups[g][0]) == findRoot(parent, i)) {
                groups[g].push_back(i);
                placed = true;
                break;
            }
        }
        if (!placed) groups.push_back(vector<int>(1, i));
    }
    return groups;
}

// ---------- 4. 逐组判状态 + 画框 ----------
vector<Target> analyze(const vector<Bar>& bars, Mat& img)
{
    vector<vector<int>> groups = groupBars(bars);
    vector<Target> targets;

    for (size_t g = 0; g < groups.size(); g++) {
        const vector<int>& idx = groups[g];
        int nH = 0, nV = 0, sumX = 0, sumY = 0;
        Rect box = bars[idx[0]].rect;

        for (size_t k = 0; k < idx.size(); k++) {
            const Bar& b = bars[idx[k]];
            if (b.horizontal) nH++; else nV++;
            sumX += b.center.x;
            sumY += b.center.y;
            box = box | b.rect;          // 合并外接框
        }
        box.x -= 10; box.y -= 10; box.width += 20; box.height += 20;

        Target t;
        t.nH = nH; t.nV = nV;
        t.center = Point(sumX / (int)idx.size(), sumY / (int)idx.size());
        t.box = box;

        // 条数 + 方向配比双条件（不依赖画面方向）：
        //   待激活 = 4 条，2 横 2 竖（画面转 90° 也还是 2 横 2 竖）
        //   已激活 = 2 条且同向（全横；画面侧转 90° 时全竖也算，摄像头歪了也能判）
        //   其他   = UNCERTAIN
        if ((int)idx.size() == 4 && nH == 2 && nV == 2)                    t.state = "TO_BE_ACTIVATED";
        else if ((int)idx.size() == 2 && (nH == 2 || nV == 2))             t.state = "ACTIVATED";
        else                                                               t.state = "UNCERTAIN";

        Scalar color = Scalar(0, 165, 255);                            // 橙：不确定
        if (t.state == "TO_BE_ACTIVATED") color = Scalar(0, 255, 0);   // 绿：待激活，可打
        else if (t.state == "ACTIVATED")  color = Scalar(0, 0, 255);   // 红：已激活，跳过

        rectangle(img, box, color, 2);
        string label = "#" + to_string(g + 1) + " " + t.state;
        int ty = max(box.y - 8, 18);                       // 贴顶时别把文字压出画面
        putText(img, label, Point(box.x, ty), FONT_HERSHEY_SIMPLEX, 0.55, color, 2);
        circle(img, t.center, 5, color, -1);

        targets.push_back(t);
    }
    return targets;
}

// ---------- 5. 处理一张图：阈值 -> 找条 -> 分组 -> 逐组判定 ----------
vector<Target> processImage(Mat& img, const string& tag, bool show)
{
    Mat hsv;
    cvtColor(img, hsv, COLOR_BGR2HSV);

    Mat mask;
    for (size_t i = 0; i < myColors.size(); i++) {
        Scalar lower(myColors[i][0], myColors[i][1], myColors[i][2]);
        Scalar upper(myColors[i][3], myColors[i][4], myColors[i][5]);
        Mat m;
        inRange(hsv, lower, upper, m);
        if (mask.empty()) mask = m.clone();
        else bitwise_or(mask, m, mask);
    }
    if (show) imshow("mask " + tag, mask);

    vector<Bar> bars = findBars(mask, img);
    vector<Target> targets = analyze(bars, img);

    cout << "=== " << tag << " : " << targets.size() << " target(s) ===" << endl;
    int toFire = 0;
    for (size_t i = 0; i < targets.size(); i++) {
        cout << "  #" << i + 1 << " " << targets[i].state
             << "  center=(" << targets[i].center.x << "," << targets[i].center.y << ")"
             << "  H=" << targets[i].nH << " V=" << targets[i].nV << endl;
        if (targets[i].state == "TO_BE_ACTIVATED") toFire++;
    }
    cout << "  to-fire targets: " << toFire << endl;

    return targets;
}

int main(int argc, char** argv) {

    // 用法：V1.exe                    默认跑 555.png + 666.png
    //       V1.exe 图片.png           跑指定图（比如多目标拼图）
    //       V1.exe --once             只处理不弹窗（自测/批处理）
    bool once = false;
    string customPath;
    for (int i = 1; i < argc; i++) {
        string a = argv[i];
        if (a == "--once") once = true;
        else customPath = a;
    }

    if (!customPath.empty()) {
        Mat img = imread(customPath);
        if (img.empty()) { cout << "read fail: " << customPath << endl; return -1; }
        processImage(img, customPath, !once);
        if (once) return 0;
        imshow("result", img);
        while (true) { if (waitKey(1) == 27) break; }   // ESC 退出
        return 0;
    }

    // 相对路径：运行前把 555.png / 666.png 放到工程目录（VS 调试时的工作目录）
    const string path555 = "555.png";
    const string path666 = "666.png";

    Mat img555 = imread(path555);
    Mat img666 = imread(path666);
    if (img555.empty()) { cout << "read fail: " << path555 << endl; return -1; }
    if (img666.empty()) { cout << "read fail: " << path666 << endl; return -1; }

    processImage(img555, "555", !once);
    processImage(img666, "666", !once);
    if (once) return 0;

    imshow("555", img555);
    imshow("666", img666);
    while (true) {
        if (waitKey(1) == 27) break;   // ESC 退出
    }
    return 0;
}
