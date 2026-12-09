#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<windows.h>
#include<conio.h>
typedef struct{
	char *name;
	char *num;
}Item;
Item *st;
int cnt,cap;
char *Dup(const char *s){
	char *p=(char*)malloc(strlen(s)+1);
	strcpy(p,s);
	return p;
}
void Hide(){
	HANDLE handle=GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO CursorInfo;
	GetConsoleCursorInfo(handle,&CursorInfo);//获取控制台光标信息
	CursorInfo.bVisible=0;//隐藏控制台光标
	SetConsoleCursorInfo(handle,&CursorInfo);//设置控制台光标状态
}
char *Plus(char *a,char *b){
	int la=(int)strlen(a),lb=(int)strlen(b);
	if(la<lb){
		char *t=a;a=b;b=t;
		int tt=la;la=lb;lb=tt;
	}
	char *res=(char*)malloc(la+2);
	int op=0,k=0;
	for(int i=0;i<lb;++i){
		int ax=a[la-1-i]-'0',bx=b[lb-1-i]-'0';
		int sum=ax+bx+op;
		op=sum/10;
		res[k++]=sum%10+'0';
	}
	for(int i=lb;i<la;++i){
		int ax=a[la-1-i]-'0';
		int sum=ax+op;
		op=sum/10;
		res[k++]=sum%10+'0';
	}
	if(op) res[k++]=op+'0';
	res[k]=0;
	if(k>1)
		for(int i=0,j=k-1;i<j;++i,--j){
			char c=res[i];res[i]=res[j];res[j]=c;
		}
	return res;
}
char *Minus(char *a,char *b){
	int la=(int)strlen(a),lb=(int)strlen(b);
	if(la<lb){
		char *t=a;a=b;b=t;
		int tt=la;la=lb;lb=tt;
	}
	char *res=(char*)malloc(la+1);
	int op=0,k=0;
	for(int i=0;i<lb;++i){
		int ax=a[la-1-i]-'0',bx=b[lb-1-i]-'0';
		int sum=ax-bx-op;
		if(sum<0){
			sum+=10;
			op=1;
		}else op=0;
		res[k++]=sum+'0';
	}
	for(int i=lb;i<la;++i){
		int ax=a[la-1-i]-'0';
		int sum=ax-op;
		if(sum<0){
			sum+=10;
			op=1;
		}else op=0;
		res[k++]=sum+'0';
	}
	while(k>1&&res[k-1]=='0') k--;
	res[k]=0;
	if(k>1)
		for(int i=0,j=k-1;i<j;++i,--j){
			char c=res[i];res[i]=res[j];res[j]=c;
		}
	return res;
}
int check(char *a,char *b){
	int la=(int)strlen(a),lb=(int)strlen(b);
	if(la<lb) return 0;
	if(la>lb) return 1;
	for(int i=0;i<la;++i)
		if(a[i]<b[i]) return 0;
	return 1;
}
int find(char *name){
	for(int i=0;i<cnt;++i)
		if(strcmp(st[i].name,name)==0) return i;
	return -1;
}
int cmp(const void *a,const void *b){
	return strcmp(((Item*)a)->name,((Item*)b)->name);
}
void set(char *name,char *num){
	int p=find(name);
	if(p!=-1){
		free(st[p].num);
		st[p].num=Dup(num);
		return;
	}
	if(cnt==cap){
		cap=cap?cap*2:8;
		st=(Item*)realloc(st,cap*sizeof(Item));
	}
	st[cnt].name=Dup(name);
	st[cnt].num=Dup(num);
	++cnt;
	qsort(st,cnt,sizeof(Item),cmp);
}
void list_path(char *buf){
	GetModuleFileName(NULL,buf,MAX_PATH);
	char *p=strrchr(buf,'\\');
	if(p!=NULL) p[1]=0;
	strcat(buf,"list.txt");
}
void Init(){
	Hide();
	char path[MAX_PATH];
	list_path(path);
	FILE *f=freopen(path,"r",stdin);
	int n=0;
	if(f!=NULL&&scanf("%d",&n)==1){
		for(int i=0;i<n;++i){
			char a[1024],b[1024];
			if(scanf("%1023s %1023s",a,b)!=2) break;
			set(a,b);
		}
	}
	fclose(stdin);
	freopen("CON","r",stdin);
}
void Exit(){
	char path[MAX_PATH];
	list_path(path);
	freopen(path,"w",stdout);
	printf("%d\n",cnt);
	for(int i=0;i<cnt;++i){
		printf("%s %s\n",st[i].name,st[i].num);
		free(st[i].name);
		free(st[i].num);
	}
	fclose(stdout);
	exit(0);
}
void read_line(char *buf,int size){
	fflush(stdout);
	if(fgets(buf,size,stdin)==NULL){
		buf[0]=0;
		return;
	}
	int n=(int)strlen(buf);
	while(n>0&&(buf[n-1]=='\n'||buf[n-1]=='\r')) buf[--n]=0;
}
void line(int nl,int cl){
	printf("+");
	for(int i=0;i<nl;++i) printf("-");
	printf("+");
	for(int i=0;i<=cl;++i) printf("-");
	printf("+\n");
}
void row(int nl,int cl,char *name,char *num){
	printf("|%-*s|%-*s|\n",nl,name,cl,num);
}
void show_list(){
	int nl=0,cl=0;
	for(int i=0;i<cnt;++i){
		int l=(int)strlen(st[i].name),c=(int)strlen(st[i].num);
		if(l>nl) nl=l;
		if(c>cl) cl=c;
	}
	system("cls");
	printf("显示存货列表\n");
	line(nl,cl);
	row(nl,cl,"name","count");
	line(nl,cl);
	for(int i=0;i<cnt;++i){
		row(nl,cl,st[i].name,st[i].num);
		line(nl,cl);
	}
	Sleep(3000);
	printf("按任意键返回主菜单\n");
	fflush(stdout);
	_getch();
}
void ruku(){
	system("cls");
	printf("入库\n");
	printf("请输入入库的物品名称：");
	char name[1024],num[1024];
	read_line(name,1024);
	for(int i=0;name[i];++i)
		if(name[i]==' ') name[i]='_';
	printf("请输入入库的数量：");
	read_line(num,1024);
	for(int i=0;num[i];++i){
		if(num[i]<'0'||num[i]>'9'){
			printf("我chove输入数量给我输好的呀！！！\n");
			Sleep(5000);
			return;
		}
	}
	int p=find(name);
	if(p==-1) set(name,num);
	else{
		char *sum=Plus(st[p].num,num);
		free(st[p].num);
		st[p].num=sum;
	}
}
void chuku(){
	system("cls");
	printf("出库\n");
	printf("请输入出库的物品名称：");
	char name[1024],num[1024];
	read_line(name,1024);
	for(int i=0;name[i];++i)
		if(name[i]==' ') name[i]='_';
	int p=find(name);
	if(p==-1){
		printf("我chove输入物品给我输好的呀！！！\n");
		Sleep(5000);
		return;
	}
	printf("请输入出库的数量：");
	read_line(num,1024);
	for(int i=0;num[i];++i){
		if(num[i]<'0'||num[i]>'9'){
			printf("我chove输入数量给我输好的呀！！！\n");
			Sleep(5000);
			return;
		}
	}
	if(!check(st[p].num,num)){
		printf("我chove输入数量给我输好的呀！！！\n");
		Sleep(5000);
		return;
	}
	char *res=Minus(st[p].num,num);
	if(strcmp(res,"0")==0){
		free(res);
		free(st[p].name);
		free(st[p].num);
		for(int i=p;i<cnt-1;++i) st[i]=st[i+1];
		--cnt;
	}else{
		free(st[p].num);
		st[p].num=res;
	}
}
void menu(){
	system("cls");
	Sleep(1000);
	printf("欢迎使用存货管理系统\n");
	Sleep(3000);
	printf("显示存货列表请按1\n");
	Sleep(3000);
	printf("入库请按2\n");
	Sleep(2000);
	printf("出库请按3\n");
	Sleep(2000);
	printf("退出请按4\n");
	Sleep(2000);
	printf("请输入您的选择：");
	char s[16];
	read_line(s,16);
	if(strcmp(s,"1")==0){
		show_list();
		return;
	}else if(strcmp(s,"2")==0){
		ruku();
	}else if(strcmp(s,"3")==0){
		chuku();
	}else if(strcmp(s,"4")==0){
		printf("退出程序\n");
		Exit();
	}else{
		system("cls");
		printf("输入错误，请重新输入\n");
	}
}
int main(){
	SetConsoleOutputCP(CP_UTF8);
	Init();
	while(1){
		menu();
	}
	return 0;
}
