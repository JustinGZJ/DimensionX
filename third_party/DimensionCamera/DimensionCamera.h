#pragma once

/*
edit: sunkun
usage:
see  demo in dllmain.cpp

*/
//snap 
#include <vector>
#include <iostream>
#include <unordered_map>

#ifdef CAM_LIBRARY
#define CAM_API __declspec(dllexport)
#else
#define CAM_API __declspec(dllimport)
#endif

#define MAX_DEVICE_NUM 16


enum DIM_ERROR {
	DIM_ERROR_SUCCESS = 0,
	DIM_ERROR_VIRTUAL_FUNCTION = 1
};

#ifdef __cplusplus
extern "C" {
#endif

//	template class CAM_API std::allocator<std::string>;
//	template class CAM_API std::vector<std::string, std::allocator<std::string> >;
	class CAM_API DimensionCamera
	{
	public:
		DimensionCamera() {}
		virtual ~DimensionCamera();

		class DimImage {
		public:
			unsigned char* data = nullptr;
			long long width = 0;
			long long height = 0;
			long long channel = 3;
		};

		class DimInfo {
		public:
			DimInfo() {}
			DimInfo(const DimInfo & dim) {

				this->UsrName = dim.UsrName;
				this->Vendor = dim.Vendor;
				this->ErrorInfo = dim.ErrorInfo;
				this->DevIndex = dim.DevIndex;
				this->Handle = dim.Handle;
				this->bayerLayout = dim.bayerLayout;
				this->payLoadSize = dim.payLoadSize;
				this->ColorFilter = dim.ColorFilter;
			}
			//appendinfo
			std::string UsrName = "0";  //dev name, will get the user name
			std::string Vendor = "";   //camera vendor name
			std::string ErrorInfo = "";
			int DevIndex = 0;          //get the index stored in DevIndex
			void* Handle = nullptr;    //camera handle
			long long bayerLayout = 0;
			long long payLoadSize = 0;
			bool isColor() { return ColorFilter; }
			void setColor(bool isTrue) { ColorFilter = isTrue; }
		protected:
			bool ColorFilter = false;
		};

		using AcqInfoList = std::vector<DimInfo>;
		using AcqHandle = void*;
		using DStringList = std::vector<std::string>;
		using Image_View = DimImage;

		/*
		* type Value:
			GigeVision2, SDK,

			info Value:
			info_boards

		*/
		virtual void  InfoFramegrabber(std::string type = "GigEVision2", std::string info = "info_boards", DStringList* Info = nullptr, DStringList* ValueList = nullptr);
		virtual int OpenFramegrabberSimgple(DimInfo*, std::string SnapMethod = "line0");
		virtual bool GrabImage(AcqHandle, DimImage* ImageData);
		//if not exist return std::string
		virtual const char* getCameraName(DimInfo* info);
		std::unordered_map<std::string, DimensionCamera*>& getCameraInfoByVendorNameCameraMap();
		//		virtual int DeviceNumber(DimInfo* dimInfo);
		//		virtual DimInfo * getDeviceDimInfo(int HandListIndex = 0);
		virtual const char* type();

		DStringList _Information, _ValueList;
		AcqInfoList HandleList;
	private:
		std::unordered_map<std::string, DimensionCamera*> CameraMap;
	};

#ifdef __cplusplus
}
#endif
