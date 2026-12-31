/**
  ******************************************************************************
  * @file   user_app.c
  * @brief  用户应用程序部分的代码
  * 
  ******************************************************************************
  */
#include "string.h"
#include "math.h"
//
#include "user_app.h"


//系统时间
RTC_DateTypeDef gSystemDate;  //获取日期结构体
RTC_TimeTypeDef gSystemTime;   //获取时间结构体
//系统任务
gTask_BitDef gTaskStateBit;  //任务执行过程中使用到的标志位
gTask_MarkEN gTaskEnMark;  //系统任务使能标识

/* The sensors can be mounted onto the board in any orientation. The mounting
 * matrix seen below tells the MPL how to rotate the raw data from thei
 * driver(s).
 * TODO: The following matrices refer to the configuration on an internal test
 * board at Invensense. If needed, please modify the matrices to match the
 * chip-to-body matrix for your particular set up.
 */
static signed char gyro_orientation[9] = {-1, 0, 0,
                                           0,-1, 0,
                                           0, 0, 1};
/*********************************************************************/
void (* g_OSTsakList[OS_TASKLISTCNT])(void);
//系统时间初始化，编译时间																					 
void System_Time_init(void)
{
	int32_t lYear = OS_YEAR ,lMonth = OS_MONTH,lDate =OS_DAY;
	int32_t lweek = 0, weekBuff = 0;
	//
	uint32_t p_BKUPReadDRx = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR0);
	//基姆拉尔森计算公式,根据输入的年月日输出星期几
	if(lMonth==1||lMonth==2) 
	{
		lMonth += 12;
		lYear--;
	}
	weekBuff=(lDate+2*lMonth+3*(lMonth+1)/5+lYear+lYear/4-lYear/100+lYear/400)%7;
	//
	switch(weekBuff)
	{
			case 0: lweek=RTC_WEEKDAY_MONDAY;			break;
			case 1: lweek=RTC_WEEKDAY_TUESDAY;		break;
			case 2: lweek=RTC_WEEKDAY_WEDNESDAY;	break;
			case 3: lweek=RTC_WEEKDAY_THURSDAY; 	break;
			case 4: lweek=RTC_WEEKDAY_FRIDAY; 		break;
			case 5: lweek=RTC_WEEKDAY_SATURDAY; 	break;
			case 6: lweek=RTC_WEEKDAY_SUNDAY; 		break;
	}
	//备份域数据读取，是否更新与保存编译时间
	if ((p_BKUPReadDRx & 0xFFFF) != RTC_BKP0RL_VAULE) 
	{
		/** Initialize RTC and set the Time and Date
		*/
		gSystemTime.Hours = OS_HOUR;
		gSystemTime.Minutes = OS_MINUTE;
		gSystemTime.Seconds = OS_SECOND;
		gSystemTime.SubSeconds = 0x0;
		gSystemTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
		gSystemTime.StoreOperation = RTC_STOREOPERATION_RESET;
		if (HAL_RTC_SetTime(&hrtc, &gSystemTime, RTC_FORMAT_BIN) != HAL_OK)		{Error_Handler();}

		gSystemDate.WeekDay = lweek;
		gSystemDate.Month = OS_MONTH;
		gSystemDate.Date = OS_DAY;
		gSystemDate.Year = OS_YEAR - 2000;
		if (HAL_RTC_SetDate(&hrtc, &gSystemDate, RTC_FORMAT_BIN) != HAL_OK)		{Error_Handler();}
		//备份寄存器DR0用于存储时间是否设置
		HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR0, (p_BKUPReadDRx & 0xFFFF0000) | RTC_BKP0RL_VAULE);
		//
		HAL_Delay(100);
	}
}
/*
**********************************************************************
* @fun     :Update_System_Time 
* @brief   :系统时间更新,并通过核心板USB转串口打印
* @param   :None
* @return  :None 
* @remark  :周期性调用-1S运行一次
**********************************************************************
*/
void Update_System_Time(void)
{
	HAL_RTC_GetTime(&hrtc, &gSystemTime, RTC_FORMAT_BIN);//获取时间
	/* Get the RTC current Date */
	HAL_RTC_GetDate(&hrtc, &gSystemDate, RTC_FORMAT_BIN);//获取日期
	//
	gTaskEnMark.UPDATE_TIME_EN = 0; 	//系统时间更新
	//输出系统时间
	#ifdef DEBUG_MODE	
		printf("sys_date:%04d%02d%02d\n\r", gSystemDate.Year+2000, gSystemDate.Month, gSystemDate.Date);
		printf("sys_time:%02d%02d%02d\n\r", gSystemTime.Hours, gSystemTime.Minutes, gSystemTime.Seconds);
	#endif // DEBUG
}

