//OpenCV
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/plot.hpp>
//std:
#include <fstream>
#include <iostream>
#include <string>

//options

struct ArgumentList {
  std::string image_name;                   //!< image file name
  int wait_t;                               //!< waiting time
};

bool ParseInputs(ArgumentList& args, int argc, char **argv);

void plot_clustered(cv::Mat image, cv::Mat labels, cv::Mat centers){
   cv::Mat segmented(image.size(), CV_8UC3);

    for (int y = 0; y < image.rows; ++y) {
        for (int x = 0; x < image.cols; ++x) {

            int i = y * image.cols + x;
            int cluster = labels.at<int>(i, 0);

            cv::Vec3b color;

            for (int c = 0; c < 3; ++c) {
              color[c] = cv::saturate_cast<uchar>(centers.at<float>(cluster, c) * 255.0f);
              }

            segmented.at<cv::Vec3b>(y, x) = color;
        }
    }
    cv::imshow("Spatial clustering", segmented);
}


int main(int argc, char **argv)
{
  int frame_number = 0;
  char frame_name[256];
  bool exit_loop = false;
  int imreadflags = cv::IMREAD_COLOR; 

  std::cout<<"Simple program."<<std::endl;

  //////////////////////
  //parse argument list:
  //////////////////////
  ArgumentList args;
  if(!ParseInputs(args, argc, argv)) {
    exit(0);
  }

  while(!exit_loop)
  {
    //generating file name
    //
    //multi frame case
    if(args.image_name.find('%') != std::string::npos)
      sprintf(frame_name,(const char*)(args.image_name.c_str()),frame_number);
    else //single frame case
      sprintf(frame_name,"%s",args.image_name.c_str());

    //opening file
    std::cout<<"Opening "<<frame_name<<std::endl;

    cv::Mat image = cv::imread(frame_name, imreadflags);
    if(image.empty())
    {
      std::cout<<"Unable to open "<<frame_name<<std::endl;
      return 1;
    }

    std::cout << "The image has " << image.channels() << 
      " channels, the size is " << image.rows << "x" << image.cols << " pixels " <<
      " the type is " << image.type() <<
      " the pixel size is " << image.elemSize() <<
      " and each channel is " << image.elemSize1() << (image.elemSize1()>1?" bytes":" byte") << std::endl;

    //////////////////////
    //processing code here
    int K_min = 1;
    int K_max = 10;
    int K_chosen = 5;

    std::vector<double> ks, costs;

    cv::Mat labels, centers;

    cv::TermCriteria criteria(cv::TermCriteria::EPS | cv::TermCriteria::MAX_ITER, 100, 0.01);

    cv::Mat pixels = image.reshape(1, image.rows * image.cols);
    pixels.convertTo(pixels, CV_32F, 1.0 / 255.0);

    for(int K = K_min; K < K_max; K++){
      double compactness = cv::kmeans(pixels, K, labels, criteria, 1, cv::KMEANS_PP_CENTERS, centers);
      std::cout << "Compactness RGB: " << compactness << std::endl;

      ks.push_back(K);
      costs.push_back(compactness);

      if(K == K_chosen){
        plot_clustered(image, labels, centers);
      }
    }
    
    cv::Mat dataX(ks);
    cv::Mat dataY(costs); 

    cv::Ptr<cv::plot::Plot2d> plot = cv::plot::Plot2d::create(dataX, dataY);

    plot->setShowGrid(true);
    plot->setShowText(true);
    plot->setPlotLineWidth(2);
    plot->setInvertOrientation(true);

    cv::Mat plotResult;
    plot->render(plotResult);

    cv::imshow("Elbow method rgb clustering", plotResult);

    std::vector<cv::Vec6f> data;

    for(int y = 0; y < image.rows; y++){
      for(int x = 0; x < image.cols; x++){
        cv::Vec3b pixel = image.at<cv::Vec3b>(y,x);
        data.emplace_back(pixel[0] / 255.0f, pixel[1] / 255.0f, pixel[2] /255.0f, float(x) / std::max(1, image.cols - 1), float(y) / std::max(1, image.rows - 1), 0);
        
      }
    }

    std::vector<double> ks_XY, costs_XY;

    for(int K = K_min; K < K_max; K++){
      double compactness = cv::kmeans(data, K, labels, criteria, 1, cv::KMEANS_PP_CENTERS, centers);
      std::cout << "Compactness RGB + XY: " << compactness << std::endl;

      ks_XY.push_back(K);
      costs_XY.push_back(compactness);

      if(K == K_chosen){
        plot_clustered(image, labels, centers);
      }
    }

    cv::Mat dataX_XY(ks_XY);
    cv::Mat dataY_XY(costs_XY); 

    cv::Ptr<cv::plot::Plot2d> plot_xy = cv::plot::Plot2d::create(dataX_XY, dataY_XY);

    plot_xy->setShowGrid(true);
    plot_xy->setShowText(true);
    plot_xy->setPlotLineWidth(2);
    plot_xy->setInvertOrientation(true);

    cv::Mat plotResult_XY;
    plot_xy->render(plotResult_XY);

    cv::imshow("Elbow method rgb + XY clustering", plotResult_XY);
    /////////////////////

    //display image
    cv::namedWindow("original image", cv::WINDOW_NORMAL); // cv::WINDOW_AUTOSIZE if you want the window to adapt to image size
    cv::imshow("original image", image);

    //wait for key or timeout
    unsigned char key = cv::waitKey(args.wait_t);
    std::cout<<"key "<<int(key)<<std::endl;

    //here you can implement some looping logic using key value:
    // - pause
    // - stop
    // - step back
    // - step forward
    // - loop on the same frame

    switch(key)
    {
      case 'p':
	std::cout << "Mat = "<< std::endl << image << std::endl;
	break;
      case 'q':
	exit_loop = true;
	break;
      case 'a':
	std::cout << "SET UNCHANGED imread()" << std::endl;
	imreadflags = cv::IMREAD_UNCHANGED; // in such a case if  we have an alpha channel, we obtain 4 channels!
	break;
      case 'c':
	std::cout << "SET COLOR imread()" << std::endl;
	imreadflags = cv::IMREAD_COLOR;  // read RGB or, rather, BGR image
	break;
      case 'g':
	std::cout << "SET GREY  imread()" << std::endl;
	imreadflags = cv::IMREAD_GRAYSCALE; // Y = 0.299 R + 0.587 G + 0.114 B
	break;
    }

    frame_number++;
  }

  return 0;
}


bool ParseInputs(ArgumentList& args, int argc, char **argv);

#if NATIVE_OPTS
// cumbersome, it requires to use "=" for args, i.e. -i=../images/Lenna.pgm
bool ParseInputs(ArgumentList& args, int argc, char **argv) {
  args.wait_t=0;

  cv::CommandLineParser parser(argc, argv,
      "{input   i|../images/Lenna.png|input image, Use %0xd format for multiple images.}"
      "{wait    t|0                  |wait before next frame (ms)}"
      "{help    h|<none>             |produce help message}"
      );

  if(parser.has("help"))
  {
    parser.printMessage();
    return false;
  }

  args.image_name = parser.get<std::string>("input");
  args.wait_t     = parser.get<int>("wait");

  return true;
}

#else

#include <unistd.h>
bool ParseInputs(ArgumentList& args, int argc, char **argv) {
  int c;
  args.wait_t = 0;

  while ((c = getopt (argc, argv, "hi:t:")) != -1)
    switch (c)
    {
      case 't':
        args.wait_t = atoi(optarg);
        break;
      case 'i':
        args.image_name = optarg;
        break;
      case 'h':
      default:
        std::cout<<"usage: " << argv[0] << " -i <image_name>"<<std::endl;
        std::cout<<"exit:  type q"<<std::endl<<std::endl;
        std::cout<<"Allowed options:"<<std::endl<<
          "   -h                       produce help message"<<std::endl<<
          "   -i arg                   image name. Use %0xd format for multiple images."<<std::endl<<
          "   -t arg                   wait before next frame (ms)"<<std::endl<<std::endl;
        return false;
    }
  return true;
}

#endif


