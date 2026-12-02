#include <iostream>
#include <vector>
#include <map>
#include "curves/curves.h"
#include <string>
#include <memory>
#include <glog/logging.h>

int main(int argc, char** argv) {
    std::map<std::string,std::unique_ptr<Curves>> curves;
    //google::InitGoogleLogging(argv[0]);

    //input 7 curves

    //google::SetStderrLogging(google::GLOG_INFO);


    //LOG(INFO) << "Server started";
    std::cout << "Server started" << std::endl;
    //google::ShutdownGoogleLogging();
}