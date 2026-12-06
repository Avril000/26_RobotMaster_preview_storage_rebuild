#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;
int main()
{
	VideoCapture cap(0);
	Mat img;
	while(1)
	{
		cap.read(img);
		imshow("img", img);
		int key = waitKey(1);
		if (key == 27) break;
	}
	return 0;
}