#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#define MAX_NAME_LENGTH 25
void* citire(void* arg){
    int c = *(int *)arg;
    int n;
    char txt[256];
    while((n = read(c, txt, sizeof(txt) - 1)) > 0){
        txt[n] = '\0';
        printf("%s", txt);
    }
    return NULL;
}
int main(){
    int c = socket(AF_INET, SOCK_STREAM, 0);
    if(c == -1){
        perror("eroare la socket");
        exit(1);
    }
    struct sockaddr_in adresa_c;
    adresa_c.sin_family = AF_INET;
    adresa_c.sin_port = htons(1234);
    adresa_c.sin_addr.s_addr = inet_addr("127.0.0.1");
    if(connect(c, (struct sockaddr*)&adresa_c, sizeof(adresa_c)) == -1){
        perror("eroare la connect");
        exit(1);
    }
    pthread_t tid;
    pthread_create(&tid, NULL, citire, &c);
    char str[256], txt[256];
    while(1){
        printf("Introduceti o comanda: \n");
        fgets(str, sizeof(str), stdin);
        str[strcspn(str, "\n")] = 0;
        write(c, str, strlen(str));
    }
    close(c);
}
