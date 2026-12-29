#pragma once
#include "Arduino.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <map>
#include <algorithm>
typedef int esp_err_t;
#define ESP_OK 0
#define HTTPD_RESP_USE_STRLEN -1
enum httpd_method_t{HTTP_GET,HTTP_POST};enum httpd_err{HTTPD_400_BAD_REQUEST,HTTPD_500_INTERNAL_SERVER_ERROR};
struct httpd_req_t{int fd;std::string q,type,hdr;bool ch=false;std::string body;size_t content_len=0;};
inline int httpd_req_recv(httpd_req_t*r,char*b,size_t n){n=std::min({n,r->body.size(),(size_t)300});memcpy(b,r->body.data(),n);r->body.erase(0,n);return n;}
#define ESP_FAIL (-1)
typedef void*httpd_handle_t;struct httpd_config_t{int stack_size;bool lru_purge_enable;int(*open_fn)(void*,int);int max_uri_handlers;bool keep_alive_enable;int keep_alive_idle,keep_alive_interval,keep_alive_count,send_wait_timeout,recv_wait_timeout;};
#define HTTPD_DEFAULT_CONFIG() {4096,false,nullptr,8}
struct httpd_uri_t{const char*uri;httpd_method_t method;esp_err_t(*handler)(httpd_req_t*);void*user_ctx;};inline std::map<std::string,httpd_uri_t>rt;
inline void httpd_resp_set_type(httpd_req_t*r,const char*t){r->type=t;}inline void httpd_resp_set_hdr(httpd_req_t*,const char*,const char*){}
inline int httpd_resp_send(httpd_req_t*r,const char*b,long n){if(n<0)n=strlen(b);std::string o="HTTP/1.1 200 OK\r\nContent-Type: "+r->type+"\r\nContent-Length: "+std::to_string(n)+"\r\n\r\n";o.append(b,n);send(r->fd,o.data(),o.size(),MSG_NOSIGNAL);return 0;}
inline int httpd_resp_send_chunk(httpd_req_t*r,const char*b,long n){std::string o;if(!r->ch){o="HTTP/1.1 200 OK\r\nContent-Type: "+r->type+"\r\nTransfer-Encoding: chunked\r\n\r\n";r->ch=true;}char h[20];snprintf(h,20,"%lx\r\n",n);o+=h;if(n)o.append(b,n);o+="\r\n";return send(r->fd,o.data(),o.size(),MSG_NOSIGNAL)<0?-1:0;}
inline int httpd_resp_send_err(httpd_req_t*r,int,const char*m){std::string o="HTTP/1.1 400 Bad\r\nContent-Length: 0\r\n\r\n";send(r->fd,o.data(),o.size(),MSG_NOSIGNAL);return 1;}
inline int httpd_req_get_url_query_str(httpd_req_t*r,char*b,size_t n){if(r->q.empty()||r->q.size()>=n)return 1;strcpy(b,r->q.c_str());return 0;}
inline int httpd_query_key_value(const char*q,const char*k,char*v,size_t n){std::string s=std::string("&")+q,K=std::string("&")+k+"=";auto p=s.find(K);if(p==s.npos)return 1;auto e=s.find('&',p+1);auto x=s.substr(p+K.size(),e==s.npos?e:e-p-K.size());if(x.size()>=n)return 1;strcpy(v,x.c_str());return 0;}
inline void httpd_register_uri_handler(httpd_handle_t,httpd_uri_t*u){rt[(u->method==HTTP_POST?"POST ":"GET ")+std::string(u->uri)]=*u;}
inline int httpd_start(httpd_handle_t*,httpd_config_t*){int s=socket(AF_INET,SOCK_STREAM,0),o=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&o,4);sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(8099);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);if(bind(s,(sockaddr*)&a,sizeof a))return 1;listen(s,8);
std::thread([s]{for(;;){int c=accept(s,0,0);std::thread([c]{std::string b;char t[2048];for(;;){auto e=b.find("\r\n\r\n");if(e==b.npos){int n=recv(c,t,2048,0);if(n<=0)break;b.append(t,n);continue;}auto sp=b.find(' '),s2=b.find(' ',sp+1);std::string how=b.substr(0,sp+1),u=b.substr(sp+1,s2-sp-1),head=b.substr(0,e);for(auto&h:head)h=tolower(h);auto cl=head.find("content-length:");size_t len=cl==head.npos?0:atoi(head.c_str()+cl+15);b.erase(0,e+4);while(b.size()<len){int n=recv(c,t,2048,0);if(n<=0)break;b.append(t,n);}httpd_req_t r{c};r.body=b.substr(0,len);r.content_len=len;b.erase(0,len);auto q=u.find('?');if(q!=u.npos){r.q=u.substr(q+1);u=u.substr(0,q);}static std::mutex m;std::lock_guard<std::mutex>l(m);if(getenv("SLOW"))std::this_thread::sleep_for(std::chrono::milliseconds(30+rand()%100+(rand()%25==0?450:0)));u=how+u;if(rt.count(u))rt[u].handler(&r);else httpd_resp_send_err(&r,0,"");}close(c);}).detach();}}).detach();return 0;}
