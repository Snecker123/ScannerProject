#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>



cv::Mat imgGray, imgCanny, imgBlur, imgDil, imgThre, imgOriginal, imgWarp;
std::vector<cv::Point> initialPoints, docPoints;

float w = 420, h = 596;


cv::Mat preProcessing(cv::Mat img) { 
	cv::cvtColor(img, imgGray, cv::COLOR_BGR2GRAY); //converts the image to gray(BGR is RGB but its convention)
	cv::GaussianBlur(imgGray, imgBlur, cv::Size(3, 3), 3, 0);// Blurs the image
	cv::Canny(imgBlur, imgCanny, 25, 75);// edge detection( common practice: use the blurred image
									     // if you decrease the threshhold numbers it will give more edges
									     // e.g. 25, 75)


	cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	// creates a kernel that can be used in dilation
	// if Size increased Dilation effect is also increased
	// there shall be used odd numbers for Size e.g. 3x3, 5x5
	cv::dilate(imgCanny, imgDil, kernel); // by dialation we mean increasing the thickness of the edges

	return imgDil;
}

std::vector<cv::Point> getContours(cv::Mat image) {
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Rect> hierarchy;

	cv::findContours(image, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

	std::vector<std::vector<cv::Point>> conPoly( contours.size() );
	std::vector<cv::Rect> boundRect( contours.size() );

	std::vector<cv::Point> biggest;

	int maxArea = 0;
	for (int i = 0; i < contours.size(); i++) {
		int area = cv::contourArea(contours[i]);
		
		std::string objectType;

		if (area > 1000) { // we work on the biggest shape found in the picture e.g. a sheet of paper
			float peri = cv::arcLength(contours[i], true);
			cv::approxPolyDP(contours[i], conPoly[i], 0.02 * peri, true);


			if (area > maxArea && conPoly[i].size() == 4) { // if it's a rectangle(shape of a document irl) and 
															// it's the biggest shape it's more likely it's the 
															// desired document that is wanted to be scanned
															// 
				//cv::drawContours(imgOriginal, conPoly, i, cv::Scalar(255, 0, 255), 5);
				biggest = { conPoly[i][0], conPoly[i][1], conPoly[i][2], conPoly[i][3] };
				maxArea = area;
			}


			//cv::drawContours(imgOriginal, conPoly, i, cv::Scalar(255, 0, 255), 2);
			//cv::rectangle(img, boundRect[i].tl(), boundRect[i].br(), cv::Scalar(0, 255, 0), 5);
		}
	}
	return biggest;
}


void drawPoints(std::vector<cv::Point> points, cv::Scalar color) { // draws points on the shape for confirmation
																   // that it's detecting the document correctly

	for (int i = 0; i < points.size(); i++) {
		cv::circle(imgOriginal, points[i], 10, color, cv::FILLED);
		putText(imgOriginal, std::to_string(i), points[i], cv::FONT_HERSHEY_PLAIN, 4, color, 4);
	}
}

std::vector<cv::Point> reorder(std::vector<cv::Point> points) {
	std::vector<cv::Point> newPoints;
	std::vector<int> sumPoints, subPoints;

	for (int i = 0; i < 4; i++) {
		sumPoints.push_back(points[i].x + points[i].y);
		subPoints.push_back(points[i].x - points[i].y);
	}


	newPoints.push_back(points[std::min_element(sumPoints.begin(), sumPoints.end()) - sumPoints.begin()]); // 0
	newPoints.push_back(points[std::max_element(subPoints.begin(), subPoints.end()) - subPoints.begin()]); // 1
	newPoints.push_back(points[std::min_element(subPoints.begin(), subPoints.end()) - subPoints.begin()]); // 2
	newPoints.push_back(points[std::max_element(sumPoints.begin(), sumPoints.end()) - sumPoints.begin()]); // 3

	return newPoints;
}


cv::Mat getWarp(cv::Mat img, std::vector<cv::Point> points, float w, float h) {

	cv::Point2f src[4] = { points[0], points[1], points[2], points[3], }; // src point we want to warp
	cv::Point2f dst[4] = { {0.0f, 0.0f}, {w, 0.0f}, {0.0f, h}, {w, h} }; // destination points

	cv::Mat matrix;
	matrix = getPerspectiveTransform(src, dst);
	warpPerspective(img, imgWarp, matrix, cv::Point(w, h));

	return imgWarp;
}




void main() {

	/*std::string path;
	std::cout << "give the path of the picture" << std::endl;
	std::cin >> path;*/

	std::string path = "Resources/poza2.jpeg";

	imgOriginal = cv::imread(path);


	//Preprocessing
	imgThre = preProcessing(imgOriginal);

	//Get contours - The biggest
	initialPoints = getContours(imgThre);
	//drawPoints(initialPoints, cv::Scalar(0, 0, 255));
	docPoints = reorder(initialPoints); // the last function ordered the points randomly, we use this function to
										// reorder the points so that the top left corner will always be no. 0
										// the top right corner will always be 1, the bottom left corner will always
										// be no. 2 and botton right will be always no.3 
	//drawPoints(docPoints, cv::Scalar(0, 255, 0));

	//Warp
	imgWarp = getWarp(imgOriginal, docPoints, w, h);

	//Crop
	int cropVal = 5;
	cv::Rect roi(cropVal, cropVal, w - (2* cropVal), h - (2* cropVal));
	cv::Mat imgCrop = imgWarp(roi);

	cv::imshow("Image", imgCrop);
	cv::waitKey(0);

	
}