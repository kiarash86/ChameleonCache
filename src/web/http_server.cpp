// A very small HTTP server (sockets of Linux / macOS and Winsock of Windows)
#include "cham/web/http_server.hpp"

#include <cctype>
#include <csignal>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET sock_t;
    static const sock_t bad_sock=INVALID_SOCKET;
    static void close_sock(sock_t s) { closesocket(s); }
#else
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <unistd.h>
    typedef int sock_t;
    static const sock_t bad_sock=-1;
    static void close_sock(sock_t s) { close(s); }
#endif

using namespace std;

namespace cham::web {

static const size_t max_request=65536;

//////////////////////////////////////////////////////////
static string lower(string s)
{
    size_t i;

    for(i=0;i<s.size();i++)
        s[i]=static_cast<char>(tolower(static_cast<unsigned char>(s[i])));

    return s;
}

//////////////////////////////////////////////////////////
static bool send_all(sock_t s,const string &data)
{
    size_t done=0;
    int n;

    while(done<data.size())
    {
#ifdef MSG_NOSIGNAL
        n=static_cast<int>(send(s,data.data()+done,static_cast<size_t>(data.size()-done),MSG_NOSIGNAL));
#else
        n=static_cast<int>(send(s,data.data()+done,static_cast<int>(data.size()-done),0));
#endif
        if(n<=0)
            return false;

        done+=static_cast<size_t>(n);
    }

    return true;
}

//////////////////////////////////////////////////////////
static void reply(sock_t s,int code,const string &type,const string &body)
{
    string text;

    if(code==200)       text="OK";
    else if(code==400)  text="Bad Request";
    else if(code==404)  text="Not Found";
    else                text="Method Not Allowed";

    string head="HTTP/1.1 "+to_string(code)+" "+text+"\r\n"
                "Content-Type: "+type+"; charset=utf-8\r\n"
                "Content-Length: "+to_string(body.size())+"\r\n"
                "Cache-Control: no-store\r\n"
                "Connection: close\r\n\r\n";

    send_all(s,head+body);
}

//////////////////////////////////////////////////////////
static bool read_file(const string &path,string &out)
{
    ifstream f(path,ios::binary);
    stringstream t;

    if(!f)
        return false;

    t<<f.rdbuf();
    out=t.str();
    return true;
}

//////////////////////////////////////////////////////////
// reads the head and the body of one request; false if it is wrong or too big
static bool read_request(sock_t s,string &head,string &body)
{
    string data;
    char buf[4096];
    size_t pos,i,len=0;
    int n;

    while((pos=data.find("\r\n\r\n"))==string::npos)
    {
        n=static_cast<int>(recv(s,buf,sizeof(buf),0));
        if(n<=0 || data.size()+static_cast<size_t>(n)>max_request)
            return false;

        data.append(buf,static_cast<size_t>(n));
    }

    head=data.substr(0,pos);
    body=data.substr(pos+4);

    // Content-Length
    string h=lower(head);
    i=h.find("\r\ncontent-length:");
    if(i!=string::npos)
    {
        try
        {
            len=static_cast<size_t>(stoul(h.substr(i+17)));
        }
        catch(const exception &)
        {
            return false;
        }
    }

    if(len>max_request)
        return false;

    while(body.size()<len)
    {
        n=static_cast<int>(recv(s,buf,sizeof(buf),0));
        if(n<=0)
            return false;

        body.append(buf,static_cast<size_t>(n));
    }

    body.resize(len);
    return true;
}

//////////////////////////////////////////////////////////
// one client : read the request, find the answer, write it
static void serve(sock_t s,web_app &app,const string &web_dir)
{
    string head,body,file,method,path,line;
    size_t a,b;

    if(!read_request(s,head,body))
    {
        reply(s,400,"text/plain","bad request");
        return;
    }

    line=head.substr(0,head.find("\r\n"));
    a=line.find(' ');
    b=line.find(' ',a==string::npos ? 0 : a+1);

    if(a==string::npos || b==string::npos)
    {
        reply(s,400,"text/plain","bad request");
        return;
    }

    method=line.substr(0,a);
    path=line.substr(a+1,b-a-1);

    if(path.find('?')!=string::npos)
        path=path.substr(0,path.find('?'));

    if(method=="POST" && path=="/api")
    {
        params p=parse_form(body);
        string cmd=p.count("cmd") ? p["cmd"] : "";

        reply(s,200,"application/json",app.handle(cmd,p));
        return;
    }

    if(method!="GET")
    {
        reply(s,405,"text/plain","method not allowed");
        return;
    }

    if(path=="/state")
    {
        reply(s,200,"application/json",app.state_json());
        return;
    }

    // only these three files can be read (nothing else of the disk)
    string type="text/html";

    if(path=="/" || path=="/index.html")    file="index.html";
    else if(path=="/app.js")                { file="app.js";    type="text/javascript"; }
    else if(path=="/style.css")             { file="style.css"; type="text/css"; }

    if(file.empty() || !read_file(web_dir+"/"+file,body))
    {
        reply(s,404,"text/plain","not found");
        return;
    }

    reply(s,200,type,body);
}

//////////////////////////////////////////////////////////
int run_server(web_app &app,const string &web_dir,int port)
{
    sock_t srv,c;
    sockaddr_in addr;

#ifdef _WIN32
    WSADATA wsa;

    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)
    {
        cerr<<"Winsock can not start\n";
        return 1;
    }
#else
    signal(SIGPIPE,SIG_IGN);
#endif

    srv=socket(AF_INET,SOCK_STREAM,0);
    if(srv==bad_sock)
    {
        cerr<<"can not make a socket\n";
        return 1;
    }

#ifndef _WIN32
    int yes=1;
    setsockopt(srv,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&yes),sizeof(yes));
#endif

    addr={};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(static_cast<unsigned short>(port));
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);        // only this computer

    if(bind(srv,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))!=0 || listen(srv,8)!=0)
    {
        cerr<<"can not use port "<<port<<" (is another program using it?)\n";
        close_sock(srv);
        return 1;
    }

    cout<<"Open http://127.0.0.1:"<<port<<" in your browser (Ctrl+C to stop)"<<endl;

    while(true)
    {
        c=accept(srv,nullptr,nullptr);
        if(c==bad_sock)
            continue;

        // a client that sends nothing must not block the server
#ifdef _WIN32
        DWORD ms=3000;
        setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&ms),sizeof(ms));
#else
        timeval tv;
        tv.tv_sec=3;
        tv.tv_usec=0;
        setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&tv),sizeof(tv));
#endif

        try
        {
            serve(c,app,web_dir);
        }
        catch(const exception &e)
        {
            cerr<<"error: "<<e.what()<<endl;
        }

        close_sock(c);
    }
}

} // namespace cham::web
