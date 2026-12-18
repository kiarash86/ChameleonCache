// cham_server : the local web page of the cache
//   cham_server [port] [web_folder]        (default : port 8080, the web folder of the project)
#include "cham/web/http_server.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#ifndef CHAM_WEB_DIR
#define CHAM_WEB_DIR "web"
#endif

using namespace std;

int main(int argc,char **argv)
{
    cham::web::web_app app;
    string dir=CHAM_WEB_DIR;
    int port=8080;

    try
    {
        if(argc>1)
            port=stoi(argv[1]);

        if(argc>2)
            dir=argv[2];

        if(port<1 || port>65535)
            throw invalid_argument("port");
    }
    catch(const exception &)
    {
        cerr<<"usage: cham_server [port 1..65535] [web_folder]\n";
        return 1;
    }

    return cham::web::run_server(app,dir,port);
}
