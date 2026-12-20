#include "P4_Touch.h"
#include "P4_Board.h"
#include <Wire.h>
namespace Touch {
    static bool active=false;
    static uint8_t addr=0;
    static uint32_t faults=0,lastPoll=0,lastFresh=0;
    static Sample sample;
    static bool readReg(uint8_t a,uint16_t reg,uint8_t *dst,size_t n){
        Wire1.beginTransmission(a);
        Wire1.write(uint8_t(reg>>8));
        Wire1.write(uint8_t(reg));
        if(Wire1.endTransmission(false)!=0)return false;
        size_t got=Wire1.requestFrom(a,n,true);
        if(got!=n){
            while(Wire1.available())Wire1.read();
            return false;
        }
        for(size_t i=0;i<n;i++)dst[i]=uint8_t(Wire1.read());
        return true;
    }
    static bool clearStatus(){
        Wire1.beginTransmission(addr);
        Wire1.write(uint8_t(0x81));
        Wire1.write(uint8_t(0x4e));
        Wire1.write(uint8_t(0));
        return Wire1.endTransmission()==0;
    }
    bool begin(){
        // Same pins and 100 kHz as vendor; do not drive RESET/INT or write GT configuration.
        if(!Wire1.begin(Board::TouchSda,Board::TouchScl,100000)){
            Serial.println("[GT911] I2C1 begin failed");
            return false;
        }
        Wire1.setTimeOut(25);
        for(uint8_t a : {uint8_t(0x5d),uint8_t(0x14)}){
            uint8_t id[4]={
            };
            if(readReg(a,0x8140,id,4)&&id[0]=='9'&&id[1]=='1'&&id[2]=='1'){
                addr=a;
                active=true;
                uint8_t cfg[4]={
                };
                Serial.printf("[GT911] ID %.4s addr=0x%02X I2C1 SDA7 SCL8\n",(char*)id,addr);
                if(readReg(a,0x8048,cfg,4))Serial.printf("[GT911] configured X=%u Y=%u\n",cfg[0]+256u*cfg[1],cfg[2]+256u*cfg[3]);
                return true;
            }
        }
        Serial.println("[GT911] no valid ID at 0x5D/0x14; serial fallback");
        return false;
    }
    bool ready(){
        return active;
    }
    uint8_t address(){
        return addr;
    }
    uint32_t errors(){
        return faults;
    }
    Sample poll(){
        sample.cancel=false;
        if(!active)return sample;
        uint32_t now=millis();
        if(now-lastPoll<8)return sample;
        lastPoll=now;
        uint8_t status=0;
        if(!readReg(addr,0x814e,&status,1)){
            ++faults;
            sample.down=false;
            sample.count=0;
            sample.cancel=true;
            return sample;
        }
        if(!(status&0x80)){
            if(sample.down&&now-lastFresh>220){
                sample.down=false;
                sample.count=0;
                sample.cancel=true;
            }
            return sample;
        }
        lastFresh=now;
        unsigned count=status&15;
        uint8_t point[16]={
        };
        bool ok=(count==1||count==2)?readReg(addr,0x814f,point,count*8):true;
        if(!clearStatus()||!ok){
            ++faults;
            sample.down=false;
            sample.count=0;
            sample.cancel=true;
            return sample;
        }
        if(count==0){
            sample.down=false;
            sample.count=0;
            return sample;
        }
        if(count>2){
            sample.down=false;
            sample.count=0;
            sample.cancel=true;
            return sample;
        }
        int x=point[1]+256*point[2],y=point[3]+256*point[4];
        if(x>4095||y>4095){
            ++faults;
            sample.down=false;
            sample.count=0;
            sample.cancel=true;
            return sample;
        }
        sample.raw={
            x,y
        };
        sample.count=count;
        if(count==2){
            int x2=point[9]+256*point[10],y2=point[11]+256*point[12];
            if(x2>4095||y2>4095){
                sample.down=false;
                sample.count=0;
                sample.cancel=true;
                return sample;
            }
            sample.second={
                x2,y2
            };
        }
        sample.down=true;
        return sample;
    }
}
