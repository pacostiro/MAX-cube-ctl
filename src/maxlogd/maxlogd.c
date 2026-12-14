/* Read-only MAX Cube sampler. Runs in foreground under systemd. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netdb.h>
#include <sqlite3.h>
#include <openssl/evp.h>
static volatile sig_atomic_t stop;
static void halt(int s){(void)s;stop=1;}
static int connect_cube(const char *host){
 struct addrinfo hints={0},*a,*p; int fd=-1;
 hints.ai_socktype=SOCK_STREAM;
 if(getaddrinfo(host,"62910",&hints,&a))return -1;
 for(p=a;p;p=p->ai_next){
  struct timeval tv={10,0};
  fd=socket(p->ai_family,p->ai_socktype,p->ai_protocol);
  if(fd<0)continue;
  setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);
  setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
  if(!connect(fd,p->ai_addr,p->ai_addrlen))break;
  close(fd);fd=-1;
 }
 freeaddrinfo(a);return fd;
}
static int sample(sqlite3 *db,const char *line){
 size_t n=strlen(line); unsigned char *b; int len,rc=-1;
 sqlite3_stmt *st=NULL; time_t now=time(NULL);
 if(!n||n%4||n>65536)return -1;
 b=malloc(n+1);if(!b)return -1;
 len=EVP_DecodeBlock(b,(const unsigned char*)line,(int)n);
 if(len<0)goto done;
 if(line[n-1]=='=')len--;
 if(line[n-2]=='=')len--;
 if(sqlite3_exec(db,"BEGIN",0,0,0)!=SQLITE_OK)goto done;
 if(sqlite3_prepare_v2(db,"INSERT OR REPLACE INTO samples VALUES(?,?,?,?,?)",-1,&st,0)!=SQLITE_OK)goto rollback;
 for(int i=0;i<len;){
  if(len-i==2&&b[i]==0xce&&b[i+1]==0)break;
  int k=b[i];if(k<6||k>=len-i)goto rollback;
  /* MAX radiator status records have 11 payload bytes. */
  if(k==11&&b[i+7]<=100){
   char addr[7];snprintf(addr,sizeof addr,"%02x%02x%02x",b[i+1],b[i+2],b[i+3]);
   sqlite3_bind_int64(st,1,now);sqlite3_bind_text(st,2,addr,-1,SQLITE_TRANSIENT);
   sqlite3_bind_int(st,3,b[i+7]);sqlite3_bind_double(st,4,(b[i+8]&127)/2.0);
   sqlite3_bind_int(st,5,b[i+6]&3);
   if(sqlite3_step(st)!=SQLITE_DONE)goto rollback;
   sqlite3_reset(st);sqlite3_clear_bindings(st);
  }
  i+=k+1;
 }
 sqlite3_finalize(st);st=NULL;
 if(sqlite3_exec(db,"COMMIT",0,0,0)==SQLITE_OK){rc=0;goto done;}
 rollback: sqlite3_finalize(st);sqlite3_exec(db,"ROLLBACK",0,0,0);
 done: free(b);return rc;
}
static int poll_cube(sqlite3 *db,const char *host){
 int fd=connect_cube(host),rc=-1; char line[65540];size_t used=0;
 if(fd<0)return -1;
 /* Cube sends H/M/C/L snapshot on connection, as in maxctl logdata. */
 time_t deadline=time(NULL)+30;
 while(!stop&&time(NULL)<deadline){
  char buf[4096];ssize_t n=recv(fd,buf,sizeof buf,0);
  if(n<=0)break;
  for(ssize_t i=0;i<n;i++){
   if(buf[i]=='\n'){
    if(used&&line[used-1]=='\r')used--;
    line[used]=0;
    if(used>=2&&line[0]=='L'&&line[1]==':'){rc=sample(db,line+2);goto done;}
    used=0;
   }else if(used<sizeof line-1)line[used++]=buf[i];else goto done;
  }
 }
 done: send(fd,"q:\r\n",4,MSG_NOSIGNAL);close(fd);return rc;
}
int main(int argc,char **argv){
 sqlite3 *db=NULL;char *end;long interval;
 if(argc!=4){fprintf(stderr,"usage: maxlogd HOST DATABASE INTERVAL_SECONDS\n");return 2;}
 errno=0;interval=strtol(argv[3],&end,10);
 if(errno||*end||interval<10||interval>86400)return 2;
 signal(SIGTERM,halt);signal(SIGINT,halt);
 if(sqlite3_open(argv[2],&db)!=SQLITE_OK)goto fail;
 sqlite3_busy_timeout(db,5000);
 if(sqlite3_exec(db,"PRAGMA journal_mode=WAL; CREATE TABLE IF NOT EXISTS samples(ts INTEGER NOT NULL,device TEXT NOT NULL,valve INTEGER NOT NULL,target REAL,mode INTEGER,PRIMARY KEY(ts,device)); CREATE INDEX IF NOT EXISTS device_time ON samples(device,ts);",0,0,0)!=SQLITE_OK)goto fail;
 while(!stop){
  if(poll_cube(db,argv[1]))fprintf(stderr,"MAX snapshot failed; retrying next interval\n");
  else fprintf(stderr,"MAX snapshot stored\n");
  struct timespec delay={interval,0};while(!stop&&nanosleep(&delay,&delay)&&errno==EINTR){}
 }
 sqlite3_close(db);return 0;
 fail: fprintf(stderr,"SQLite initialization failed: %s\n",db?sqlite3_errmsg(db):"unknown");sqlite3_close(db);return 1;
}
