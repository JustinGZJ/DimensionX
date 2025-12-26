#ifndef HALKIT_H
#define HALKIT_H

#include "HalconCpp.h"
#include "opencv.hpp"
#include <QWidget>
#include <QImage>
#include <QPixmap>


#ifndef RELEASE
#define RELEASE(x) {if(nullptr != x) delete x;}
#endif

class HALKit
{
public:

    HALKit();

    static bool isImageEmtpy(const HalconCpp::HObject & Image)
    {
        using namespace HalconCpp;
        HTuple isEqual = 1;
        try{
            HObject emptyObj;
            GenEmptyObj(&emptyObj);
            TestEqualObj(emptyObj, Image, &isEqual);
        }
        catch(HalconCpp::HException & Error)
        {
            Q_UNUSED(Error);
        }
        return (bool)(1==isEqual);
    }

    static void HObject2Mat(HalconCpp::HObject& shobj,cv::Mat &dst)
    {
        try {
            using namespace HalconCpp;
            HTuple cType, wid, hgt, htCh = 6;
            HObject Hobj;
            ConvertImageType(shobj, &Hobj, "byte");
            CountChannels(Hobj, &htCh);
            int W, H;
            CV_Assert(UNDEF_PAR != htCh.Type());// throw std::exception("UNDEF_PAR != htCh.Type()");
            if (htCh[0].I() == 1)
            {
                HTuple ptr;
                GetImagePointer1(Hobj, &ptr, &cType, &wid, &hgt);
                W = static_cast<int>(wid[0].L());
                H = static_cast<int>(hgt[0].L());
                dst = cv::Mat(H, W, CV_8UC1, cv::Scalar(0, 0, 0));
                uchar* pdata = (uchar*)ptr[0].L();
                memcpy(dst.data, pdata, W * H);
            }
            else if (htCh[0].I() == 3)
            {
                HTuple ptrR, ptrG, ptrB;
                GetImagePointer3(Hobj,&ptrR,&ptrG,&ptrB,&cType,&wid,&hgt);
                W=static_cast<int>(wid);
                H=static_cast<int>(hgt);
                dst.create(H,W,CV_8UC3);
                std::vector<cv::Mat> vecM(3);
                vecM[2].create(H,W,CV_8UC1);
                vecM[1].create(H,W,CV_8UC1);
                vecM[0].create(H,W,CV_8UC1);
                uchar* pr=(uchar*)ptrR[0].L();
                uchar* pg=(uchar*)ptrG[0].L();
                uchar* pb=(uchar*)ptrB[0].L();
                memcpy(vecM[2].data,pr,H*W);
                memcpy(vecM[1].data,pg,H*W);
                memcpy(vecM[0].data,pb,H*W);
                cv::merge(vecM,dst);
            }
            else {
                throw std::exception("image channel is not 1 or 3");
            }
        }
        catch (cv::Exception ex)
        {
            throw std::exception(ex.what());
        }
        catch (HalconCpp::HException ex)
        {
            Q_UNUSED(ex);
            throw std::exception("Error In Hobj 2 Mat\n");
        }
    }

    static void MatToHObj(const cv::Mat & image, HalconCpp::HObject &Hobj)
    {
        CV_Assert(!image.empty());
        using namespace cv;
        using namespace HalconCpp;
        uchar * dataR = nullptr;
        uchar * dataG = nullptr;
        uchar * dataB = nullptr;
        try{
            auto height = image.rows;
            auto width = image.cols;
            if(image.type() == CV_8UC3)
            {
                std::vector<cv::Mat> imgchannel;
                cv::split(image,imgchannel);
                Mat imgB=imgchannel[0];
                Mat imgG=imgchannel[1];
                Mat imgR=imgchannel[2];
                dataR=new uchar[height*width];
                dataG=new uchar[height*width];
                dataB=new uchar[height*width];
                for(int i=0;i<height;i++)
                {
                    memcpy(dataR+width*i,imgR.data+imgR.step*i,width);
                    memcpy(dataG+width*i,imgG.data+imgG.step*i,width);
                    memcpy(dataB+width*i,imgB.data+imgB.step*i,width);
                }
                GenImage3(&Hobj,"byte",width,height,(Hlong)dataR,(Hlong)dataG,(Hlong)dataB);
            }
            else if(image.type() == CV_8UC1)
            {
                GenImage1(&Hobj,"byte",width,height,(Hlong)image.data);
            }
        }catch(cv::Exception & e){
            RELEASE(dataR);
            RELEASE(dataG);
            RELEASE(dataB);
            throw std::exception(e.what());
        }catch(HalconCpp::HException & e){
            RELEASE(dataR);
            RELEASE(dataG);
            RELEASE(dataB);
            (void)e;
            throw std::exception("convert failed");
        }
        RELEASE(dataR);
        RELEASE(dataG);
        RELEASE(dataB);
    }

    static void MatToHObj1(const cv::Mat & image, HalconCpp::HObject &Hobj)
    {
        try{
            CV_Assert(!image.empty());
            using namespace cv;
            using namespace HalconCpp;

            static int hgt= 0;//image.rows;
            static int wid= 0;//image.cols;
            int i;
            static uchar * grayData = nullptr;
            static uchar * dataR = nullptr;
            static uchar * dataG = nullptr;
            static uchar * dataB = nullptr;
            //	CV_8UC3
            if(image.type() == CV_8UC3)
            {
                static int height = 0;
                static int width = 0;
                std::vector<cv::Mat> imgchannel;
                cv::split(image,imgchannel);
                Mat imgB=imgchannel[0];
                Mat imgG=imgchannel[1];
                Mat imgR=imgchannel[2];
                if((height != image.rows) || (width!= image.cols) || (nullptr == dataR) || (nullptr == dataG) || (nullptr == dataB)){
                    height = image.rows;
                    width = image.cols;
                    if(nullptr != dataR){
                        delete dataR;
                    }
                    if(nullptr != dataG){
                        delete dataG;
                    }
                    if(nullptr!=dataB){
                        delete dataB;
                    }
                    dataR=new uchar[height*width];
                    dataG=new uchar[height*width];
                    dataB=new uchar[height*width];
                }
                for(i=0;i<height;i++)
                {
                    memcpy(dataR+width*i,imgR.data+imgR.step*i,width);
                    memcpy(dataG+width*i,imgG.data+imgG.step*i,width);
                    memcpy(dataB+width*i,imgB.data+imgB.step*i,width);
                }
                GenImage3(&Hobj,"byte",width,height-1,(Hlong)dataR,(Hlong)dataG,(Hlong)dataB);
            }
            //	CV_8UCU1
            else if(image.type() == CV_8UC1)
            {
                if(hgt!=image.rows || wid != image.cols || nullptr == grayData){
                    hgt = image.rows;
                    wid = image.cols;
                    grayData = new uchar[hgt*wid];
                }
                GenImage1(&Hobj,"byte",wid,hgt-1,(Hlong)image.data);
            }
        }catch(cv::Exception & e){
            throw std::exception(e.what());
        }catch(HalconCpp::HException & e){
            throw e;
        }
    }

    static void MatToHObj2(const cv::Mat & image, HalconCpp::HObject &Hobj)
    {
        try{
            CV_Assert(!image.empty());
            using namespace cv;
            using namespace HalconCpp;

            static int hgt= 0;//image.rows;
            static int wid= 0;//image.cols;
            int i;
            static uchar * grayData = nullptr;
            static uchar * dataR = nullptr;
            static uchar * dataG = nullptr;
            static uchar * dataB = nullptr;
            //	CV_8UC3
            if(image.type() == CV_8UC3)
            {
                static int height = 0;
                static int width = 0;
                std::vector<cv::Mat> imgchannel;
                cv::split(image,imgchannel);
                Mat imgB=imgchannel[0];
                Mat imgG=imgchannel[1];
                Mat imgR=imgchannel[2];
                if((height != image.rows) || (width!= image.cols) || (nullptr == dataR) || (nullptr == dataG) || (nullptr == dataB)){
                    height = image.rows;
                    width = image.cols;
                    if(nullptr != dataR){
                        delete dataR;
                    }
                    if(nullptr != dataG){
                        delete dataG;
                    }
                    if(nullptr!=dataB){
                        delete dataB;
                    }
                    dataR=new uchar[height*width];
                    dataG=new uchar[height*width];
                    dataB=new uchar[height*width];
                }
                for(i=0;i<height;i++)
                {
                    memcpy(dataR+width*i,imgR.data+imgR.step*i,width);
                    memcpy(dataG+width*i,imgG.data+imgG.step*i,width);
                    memcpy(dataB+width*i,imgB.data+imgB.step*i,width);
                }
                GenImage3(&Hobj,"byte",width,height-1,(Hlong)dataR,(Hlong)dataG,(Hlong)dataB);
            }
            //	CV_8UCU1
            else if(image.type() == CV_8UC1)
            {
                if(hgt!=image.rows || wid != image.cols || nullptr == grayData){
                    hgt = image.rows;
                    wid = image.cols;
                    grayData = new uchar[hgt*wid];
                }
                GenImage1(&Hobj,"byte",wid,hgt-1,(Hlong)image.data);
            }
        }catch(cv::Exception & e){
            throw std::exception(e.what());
        }catch(HalconCpp::HException & e){
            throw e;
        }
    }

    static void MatToHObj3(const cv::Mat & image, HalconCpp::HObject &Hobj)
    {
        try{
            CV_Assert(!image.empty());
            using namespace cv;
            using namespace HalconCpp;

            static int hgt= 0;//image.rows;
            static int wid= 0;//image.cols;
            int i;
            static uchar * grayData = nullptr;
            static uchar * dataR = nullptr;
            static uchar * dataG = nullptr;
            static uchar * dataB = nullptr;
            //	CV_8UC3
            if(image.type() == CV_8UC3)
            {
                static int height = 0;
                static int width = 0;
                std::vector<cv::Mat> imgchannel;
                cv::split(image,imgchannel);
                Mat imgB=imgchannel[0];
                Mat imgG=imgchannel[1];
                Mat imgR=imgchannel[2];
                if((height != image.rows) || (width!= image.cols) || (nullptr == dataR) || (nullptr == dataG) || (nullptr == dataB)){
                    height = image.rows;
                    width = image.cols;
                    if(nullptr != dataR){
                        delete dataR;
                    }
                    if(nullptr != dataG){
                        delete dataG;
                    }
                    if(nullptr!=dataB){
                        delete dataB;
                    }
                    dataR=new uchar[height*width];
                    dataG=new uchar[height*width];
                    dataB=new uchar[height*width];
                }
                for(i=0;i<height;i++)
                {
                    memcpy(dataR+width*i,imgR.data+imgR.step*i,width);
                    memcpy(dataG+width*i,imgG.data+imgG.step*i,width);
                    memcpy(dataB+width*i,imgB.data+imgB.step*i,width);
                }
                GenImage3(&Hobj,"byte",width,height-1,(Hlong)dataR,(Hlong)dataG,(Hlong)dataB);
            }
            //	CV_8UCU1
            else if(image.type() == CV_8UC1)
            {
                if(hgt!=image.rows || wid != image.cols || nullptr == grayData){
                    hgt = image.rows;
                    wid = image.cols;
                    grayData = new uchar[hgt*wid];
                }
                GenImage1(&Hobj,"byte",wid,hgt-1,(Hlong)image.data);
            }
        }catch(cv::Exception & e){
            throw std::exception(e.what());
        }catch(HalconCpp::HException & e){
            throw e;
        }
    }

    static void MatToHObj4(const cv::Mat & image, HalconCpp::HObject &Hobj)
    {
        try{
            CV_Assert(!image.empty());
            using namespace cv;
            using namespace HalconCpp;

            static int hgt= 0;//image.rows;
            static int wid= 0;//image.cols;
            int i;
            static uchar * grayData = nullptr;
            static uchar * dataR = nullptr;
            static uchar * dataG = nullptr;
            static uchar * dataB = nullptr;
            //	CV_8UC3
            if(image.type() == CV_8UC3)
            {
                static int height = 0;
                static int width = 0;
                std::vector<cv::Mat> imgchannel;
                cv::split(image,imgchannel);
                Mat imgB=imgchannel[0];
                Mat imgG=imgchannel[1];
                Mat imgR=imgchannel[2];
                if((height != image.rows) || (width!= image.cols) || (nullptr == dataR) || (nullptr == dataG) || (nullptr == dataB)){
                    height = image.rows;
                    width = image.cols;
                    if(nullptr != dataR){
                        delete dataR;
                    }
                    if(nullptr != dataG){
                        delete dataG;
                    }
                    if(nullptr!=dataB){
                        delete dataB;
                    }
                    dataR=new uchar[height*width];
                    dataG=new uchar[height*width];
                    dataB=new uchar[height*width];
                }
                for(i=0;i<height;i++)
                {
                    memcpy(dataR+width*i,imgR.data+imgR.step*i,width);
                    memcpy(dataG+width*i,imgG.data+imgG.step*i,width);
                    memcpy(dataB+width*i,imgB.data+imgB.step*i,width);
                }
                GenImage3(&Hobj,"byte",width,height-1,(Hlong)dataR,(Hlong)dataG,(Hlong)dataB);
            }
            //	CV_8UCU1
            else if(image.type() == CV_8UC1)
            {
                if(hgt!=image.rows || wid != image.cols || nullptr == grayData){
                    hgt = image.rows;
                    wid = image.cols;
                    grayData = new uchar[hgt*wid];
                }
                GenImage1(&Hobj,"byte",wid,hgt-1,(Hlong)image.data);
            }
        }catch(cv::Exception & e){
            throw std::exception(e.what());
        }catch(HalconCpp::HException & e){
            throw e;
        }
    }

    static QPixmap HalToQPixmap( HalconCpp::HObject &HObj);
};

#endif // HALKIT_H
