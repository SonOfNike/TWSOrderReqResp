cmake_minimum_required(VERSION 3.10.0)
project(TWSOrderReqResp VERSION 0.1.0 LANGUAGES C CXX)

set(TWS_API_DIR "/home/git_repos/twsapi/IBJts/source/cppclient")

file(GLOB IB_CLIENT_SOURCES 
    "${TWS_API_DIR}/client/*.cpp"
)

# 2. Grab all generated Protobuf files
file(GLOB IB_PROTO_SOURCES 
    "${TWS_API_DIR}/client/protobufUnix/*.pb.cc"
)

add_executable(TWSOrderReqResp main.cpp
                    ReqEngine.cpp
                    ShmemManager.cpp
                    ../Utils/SymbolIDManager.cpp
                    ../Utils/simdjson/simdjson.cpp
                    ${IB_CLIENT_SOURCES} 
                    ${IB_PROTO_SOURCES} 
)

target_include_directories(TWSOrderReqResp PRIVATE 
    "${TWS_API_DIR}/client"
    "${TWS_API_DIR}/client/protobufUnix"
)

find_package(Protobuf REQUIRED)

target_link_libraries(TWSOrderReqResp PRIVATE 
    protobuf::libprotobuf 
    "${TWS_API_DIR}/client/lib/libbid.a"
)

include(CTest)
enable_testing()

set_property(TARGET TWSOrderReqResp PROPERTY CXX_STANDARD 17)