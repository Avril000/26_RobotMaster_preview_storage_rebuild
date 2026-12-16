#include <iostream>
#include <cstdio>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

int main()
{
    VideoCapture cap(1, CAP_DSHOW);
    if (!cap.isOpened()) { cout << "camera open failed" << endl; return -1; }

    // 尝试 1280x720；摄像头不支持会自动回退，实际分辨率会显示在画面上
    cap.set(CAP_PROP_FRAME_WIDTH, 1280);
    cap.set(CAP_PROP_FRAME_HEIGHT, 720);

    Mat img;
    int frames = 0;
    double fps = 0;
    int64 t0 = getTickCount();

    while (true)
    {
        cap >> img;
        if (img.empty()) break;

        frames++;
        double sec = (getTickCount() - t0) / getTickFrequency();
        if (sec >= 0.5) { fps = frames / sec; frames = 0; t0 = getTickCount(); }

        // rotate(img, img, ROTATE_90_CLOCKWISE);   // 画面方向不对就打开这行

        char buf[64];
        snprintf(buf, sizeof(buf), "%dx%d  %.0f fps", img.cols, img.rows, fps);
        putText(img, buf, Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 255, 0), 2);

        imshow("img", img);
        int key = waitKey(1);
        if (key == 27) break;
    }
    cap.release();
    return 0;
}
