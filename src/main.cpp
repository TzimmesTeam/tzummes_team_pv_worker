#include <iostream>
#include <vector>
#include <map>
#include "curves/curves.h"
#include <string>
#include <memory>
#include <glog/logging.h>
#include "io/console_io.h"

int main(int argc, char** argv) {
    std::map<std::string,std::unique_ptr<Curves>> curves;
    std::map<std::string,std::unique_ptr<Cf>> cfs;
    console_io input;

    google::InitGoogleLogging(argv[0]);
    google::SetStderrLogging(google::GLOG_INFO);
    LOG(INFO) << "Server started";
    google::ShutdownGoogleLogging();

    std::cout << "Server started" << std::endl;

    curves = input.getCurve();
    cfs = input.getCF();


}