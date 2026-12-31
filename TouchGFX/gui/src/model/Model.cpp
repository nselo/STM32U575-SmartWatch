#include <gui/common/WatchDemo.hpp>
#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>

#if defined LINK_HARDWARE 	//TuchGFX仿真与实际硬件操作隔离
	//头文件包含
	extern "C"
	{
	#include "user_app.h"
	}
	extern RTC_DateTypeDef gSystemDate;  //获取日期结构体
	extern RTC_TimeTypeDef gSystemTime;   //获取时间结构体
	extern gTask_MarkEN gTaskEnMark;  //系统任务使能标识
	extern volatile uint8_t gLastTimeSeconds;	//上一次的时间	
	volatile uint8_t gLastTimeSeconds = 0;	//上一次的时间	
#else //Designer仿真
	#include <ctime>
	#ifndef _MSC_VER
	#include <sys/time.h>
	#endif /* _MSC_VER*/
	//
#endif
Model::Model() : modelListener(0)
{

}

void Model::tick()
{
	static uint8_t tickCount = 0;	//减少数据上传的次数，优化界面刷新
	tickCount++;	
#if defined LINK_HARDWARE
	//更新日期与时间
	if(gSystemTime.Seconds != gLastTimeSeconds)	//每秒同步一次界面时间
	{
		modelListener->updateDate(gSystemDate.Year,gSystemDate.Month,gSystemDate.Date,gSystemDate.WeekDay);
		modelListener->updateTime(gSystemTime.Hours, gSystemTime.Minutes, gSystemTime.Seconds);
		//更新新值
		gLastTimeSeconds = gSystemTime.Seconds;	
	}
#else //Designer仿真
		int d[5];
        int seconds=WatchDemo::readClock(d);
        modelListener->updateTime(d[3],d[4],seconds);
        modelListener->updateDate(d[0]-2000,d[1],d[2],0);
#endif
}


