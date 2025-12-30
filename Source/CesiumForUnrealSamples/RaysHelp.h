//#include "RadarDataBuff.h"
//#include "RadarScattering.h"
#define CARRIERFREQ 2100  //MHz
#define TRANSMITPOWER 43  //dbm
#define ATTENNAGAIN 17  //dbm

#define MIN_POWER -300
struct RayInfo {
	FVector source_position;
	FVector target_position;
	int32 Row;
	int32 Column;
	int BsIndex;
	int RayLevel;
	float RayPower;
	float TotalDist = 0;
	float RCSdB = 0;
	int8 RayType; //1表示镜面反射，2表示绕射，3表示散射	
	std::uint32_t ActorType;
	int32 FatherRayIndex;
	//FVector wedge_l;
	//FVector wedge_0;
	//FVector wedge_n;
	//RayAngle rayAngle;
	int32 RayIndex;
};
class RaysHelp
{
public:
	RaysHelp();
	//UpdateCurrRayStart(FVector StartPoint, FVector Direction);
	std::vector<RayInfo>* GetRaySet();
	//int32 GetCurrRayIndex();
	void UpdateCurrRayStart(int BsIndex, int32 Row, int32 Column, FVector StartPoint, int RayType, int32 FatherRayIndex, RayAngle rayAngle);
	bool UpdateCurrRayEnd(FVector EndPoint, int& isV2XContinue);
	float FreeSpacePropagationPathLoss(float K1, float K2, float K3, float Freq, float Dist);
	void PushBackOneRay(RayInfo mOneRay);
	float Acos(FVector line0, FVector line1);
	~RaysHelp();
private:
	std::vector<RayInfo> mRaySet;
	//RadarScattering mRadarScattering;
public:
	std::vector<RayInfo> mBoundSet;
	RayInfo mCurrRay;
	//int32 mCurrRayIndex;
};