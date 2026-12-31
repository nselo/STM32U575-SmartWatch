#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>
extern "C" {
#include "stdint.h"
}
class ModelListener
{
public:
    ModelListener() : model(0) {}
    
    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }
		//更新日期和时间
		virtual void updateDate(uint8_t Year, uint8_t Month, uint8_t Date, uint8_t WeekDay) {}
		virtual void updateTime(uint8_t Hours, uint8_t Minutes, uint8_t Seconds) {}
protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
