#pragma once
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>

class GameClock {
    // One real second advances one game minute.
    static constexpr double dayMinutes=24*60;
    double minute=9*60;

    static int number(const std::string& value){
        if(value.empty() || value.size()>2 || value.find_first_not_of("0123456789")!=std::string::npos)return -1;
        return std::stoi(value);
    }
    static int parse(const std::string& arg){
        if(arg=="day")return 9*60;
        if(arg=="night")return 21*60;
        if(arg=="noon")return 12*60;
        if(arg=="midnight")return 0;
        if(arg=="sunrise")return 6*60;
        if(arg=="sunset")return 18*60;
        auto colon=arg.find(':');
        int h=number(arg.substr(0,colon)),m=0;
        if(colon!=std::string::npos){
            if(arg.size()!=colon+3)return -1;
            m=number(arg.substr(colon+1));
        }
        return h>=0 && h<24 && m>=0 && m<60 ? h*60+m : -1;
    }
public:
    void advance(double seconds){minute=std::fmod(minute+seconds,dayMinutes);}
    void setMinutes(int value){minute=(value%1440+1440)%1440;}
    void adjustMinutes(int delta){setMinutes(int(minute)+delta);}
    float phase()const{return float(minute/dayMinutes);}
    std::string time()const{
        char value[16];
        std::snprintf(value,sizeof(value),"%02d:%02d",int(minute)/60,int(minute)%60);
        return value;
    }
    std::string submit(const std::string& line){
        std::istringstream input(line);
        std::string cmd,arg,extra;
        if(!(input>>cmd))return {};
        if(cmd.front()!='/')return "You  "+line;
        input>>arg;
        for(auto* word:{&cmd,&arg})
            for(char& c:*word)if(c>='A' && c<='Z')c+='a'-'A';
        if(cmd!="/time")return "Unknown command. Try /time";
        if(arg.empty())return "Time  "+time();
        int target=parse(arg);
        if(target<0 || input>>extra)return "Usage  /time day, night or HH:MM (00:00-23:59)";
        setMinutes(target);
        return "Time set to  "+time();
    }
};
