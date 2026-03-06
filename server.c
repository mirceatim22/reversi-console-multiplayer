#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#define MAX_PLAYERS 30
#define MAX_NAME_LENGTH 25
struct jucator{
    char nume[MAX_NAME_LENGTH + 1];
    int online;
    int s;
    int in_joc;
    char adversar[MAX_NAME_LENGTH + 1];
    char invitatie[MAX_NAME_LENGTH + 1];
    int invitatie_trimisa;
}jucatori[MAX_PLAYERS];
struct joc{
    int jucator1;
    int jucator2;
    char tabla[8][8];
    int turn;
    int state;
}jocuri[MAX_PLAYERS];
void init_board(char board[8][8]){
    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){
            board[i][j] = '.';
        }
    }
    board[3][3] = 'O';
    board[3][4] = 'X';
    board[4][3] = 'X';
    board[4][4] = 'O';
}
void incepe_joc(int jucator1, int jucator2){
    struct joc joc_nou;
    joc_nou.jucator1 = jucator1;
    joc_nou.jucator2 = jucator2;
    joc_nou.turn = 1;
    joc_nou.state = 0;
    jucatori[jucator1].in_joc = 1;
    jucatori[jucator2].in_joc = 1;
    init_board(joc_nou.tabla);
    int index_joc_nou = -1;
    for(int i = 0; i < MAX_PLAYERS; i++){
        if(jocuri[i].state == -1){
            jocuri[i] = joc_nou;
            break;
        }
    }
    char t[256];
    int index = 0;
    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){
            t[index] = joc_nou.tabla[i][j];
            index++;
            t[index] = ' ';
            index++;
        }
        t[index] = '\n';
        index++;
        if(i == 7){
            for(int k = 0; k < 16; k ++){
                t[index] = '-';
                index++;
            }
            t[index] = '\n';
            index++;
        }
    }
    write(jucatori[joc_nou.jucator1].s, t, index);
    write(jucatori[joc_nou.jucator2].s, t, index);
}
void realizare_mutare(char tabla[8][8], int x, int y, char c){
    char piesa_adversar;
    tabla[x][y] = c;
    if(c == 'O'){
        piesa_adversar = 'X';
    }else {
        piesa_adversar = 'O';
    }
    int dx[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int dy[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
    for(int i = 0; i < 8; i++){
        int k = 0;
        int nx = x + dx[i];
        int ny = y + dy[i];
        while(nx >= 0 && ny >= 0 && nx < 8 && ny < 8 && tabla[nx][ny] == piesa_adversar){
            nx = nx + dx[i];
            ny = ny + dy[i];
            k = 1;
        }
        if(k == 1 && nx >= 0 && ny >= 0 && ny < 8 && nx < 8 && tabla[nx][ny] == c){
            int y2 = y + dy[i];
            int x2 = x + dx[i];
            while(x2 != nx || y2 != ny){
                tabla[x2][y2] = c;
                x2 = x2 + dx[i];
                y2 = y2 + dy[i];
            }
        }
    }
}
int mutare_corecta(char tabla[8][8], int x, int y, char c){
    if(x < 0 || y < 0 || x > 7 || y > 7)
        return 0;
    if(tabla[x][y] != '.')
        return 0;
    char piesa_adversar;
    if(c == 'O'){
        piesa_adversar = 'X';
    }else {
        piesa_adversar = 'O';
    }
    int dx[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int dy[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
    for(int i = 0; i < 8; i++){
        int nx = x + dx[i];
        int ny = y + dy[i];
        if((nx < 0 || ny < 0 || nx > 7 || ny > 7) || (tabla[nx][ny] != piesa_adversar))
            continue;
        while(1){
            nx = nx + dx[i];
            ny = ny + dy[i];
            if(nx < 0 || ny < 0 || nx > 7 || ny > 7)
                break;
            if(tabla[nx][ny] == '.')
                break;
            if(tabla[nx][ny] == c)
                return 1;
        }
    }
    return 0;
}

int finalul_jocului(int joc_index){
    int jucator_crt;
    if(jocuri[joc_index].turn == 1){
        jucator_crt = jocuri[joc_index].jucator1;
    }
    else{
        jucator_crt = jocuri[joc_index].jucator2;
    }
    char piesa_crt;
    if(jucator_crt == jocuri[joc_index].jucator1){
        piesa_crt = 'X';
    }
    else{
        piesa_crt = 'O';
    }
    int mutare = 0;
    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){
            if(mutare_corecta(jocuri[joc_index].tabla, i, j, piesa_crt) == 1){
                mutare = 1;
                break;
            }
        }
    }
    if(mutare == 0)
        return 1;
    int full = 1;
    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){
            if(jocuri[joc_index].tabla[i][j] == '.'){
                full = 0;
                break;
            }
        }
    }
    if(full == 1)
        return 1;
    return 0;
}
void update_clasament(char nume[]){
    FILE* f = fopen("clasament.txt", "r");
    if(f == NULL){
        printf("Eroare la fopen!\n");
        return;
    }
    int i = 0;
    int gasit = 0;
    int nr_victorii[MAX_PLAYERS] = {0};
    char jucatorii[MAX_PLAYERS][MAX_NAME_LENGTH + 1] = {{0}};
    while(fscanf(f, "%s %d", jucatorii[i], &nr_victorii[i]) == 2){
        if(strcmp(nume, jucatorii[i]) == 0){
            nr_victorii[i]++;
            gasit = 1;
        }
        i++;
        if(i >= MAX_PLAYERS)
            break;
    }
    fclose(f);
    if(i < MAX_PLAYERS && gasit == 0){
        strcpy(jucatorii[i], nume);
        nr_victorii[i] = 1;
        i++;
    }
    int k = 1;
    while(k){
        k = 0;
        for(int j = 0; j < i - 1; j++){
            if(nr_victorii[j] < nr_victorii[j + 1]){
                k = 1;
                int a = nr_victorii[j];
                nr_victorii[j] = nr_victorii[j + 1];
                nr_victorii[j + 1] = a;
                char b[MAX_NAME_LENGTH + 1];
                strcpy(b, jucatorii[j]);
                strcpy(jucatorii[j], jucatorii[j + 1]);
                strcpy(jucatorii[j + 1], b);
            }
        }
    }
    f = fopen("clasament.txt", "w");
    if(f == NULL){
        printf("Eroare la fopen!\n");
        return;
    }
    for(int j = 0; j < i; j++){
        fprintf(f, "%s %d\n", jucatorii[j], nr_victorii[j]);
    }
    fclose(f);
}
void move(int joc_index, int player_index, int x, int y){
    char c;
    if(player_index == jocuri[joc_index].jucator1){
        c = 'X';
    }else {
        c = 'O';
    }
    if((jocuri[joc_index].turn == 1 && player_index != jocuri[joc_index].jucator1) || (jocuri[joc_index].turn == 2 && player_index != jocuri[joc_index].jucator2)){
        char t[256] = "Nu este randul dumneavoastra!\n";
        write(jucatori[player_index].s, t, strlen(t));
        return;
    }
    if(!mutare_corecta(jocuri[joc_index].tabla, x, y, c)){
        char t[256] = "Mutare gresita!\n";
        write(jucatori[player_index].s, t, strlen(t));
        return;
    }
    realizare_mutare(jocuri[joc_index].tabla, x, y, c);
    if(jocuri[joc_index].turn == 1){
        jocuri[joc_index].turn = 2;
    }else {
        jocuri[joc_index].turn = 1;
    }
    char t[256];
    int index = 0;
    for(int i = 0; i < 8; i++){
        for(int j = 0; j < 8; j++){
            t[index] = jocuri[joc_index].tabla[i][j];
            index++;
            t[index] = ' ';
            index++;
        }
        t[index] = '\n';
        index++;
        if(i == 7){
            for(int k = 0; k < 16; k ++){
                t[index] = '-';
                index++;
            }
            t[index] = '\n';
            index++;
        }
    }
    write(jucatori[jocuri[joc_index].jucator1].s, t, index);
    write(jucatori[jocuri[joc_index].jucator2].s, t, index);
    if(finalul_jocului(joc_index)){
        char t[256] = "Jocul s-a incheiat!\n";
        write(jucatori[jocuri[joc_index].jucator1].s, t, strlen(t));
        write(jucatori[jocuri[joc_index].jucator2].s, t, strlen(t));
        int x_cnt = 0, o_cnt = 0;
        for(int i = 0; i < 8; i++){
            for(int j = 0; j < 8; j++){
                if(jocuri[joc_index].tabla[i][j] == 'X'){
                    x_cnt++;
                }
                if(jocuri[joc_index].tabla[i][j] == 'O'){
                    o_cnt++;
                }
            }
        }
        if(x_cnt == o_cnt){
            char t[256] = "Remiza!\n";
            write(jucatori[jocuri[joc_index].jucator1].s, t, strlen(t));
            write(jucatori[jocuri[joc_index].jucator2].s, t, strlen(t));
        }
        else if(x_cnt > o_cnt){
            char t[256];
            strcpy(t, jucatori[jocuri[joc_index].jucator1].nume);
            strcat(t, " castiga!\n");
            write(jucatori[jocuri[joc_index].jucator1].s, t, strlen(t));
            write(jucatori[jocuri[joc_index].jucator2].s, t, strlen(t));
            update_clasament(jucatori[jocuri[joc_index].jucator1].nume);
        }
        else if(o_cnt > x_cnt){
            char t[256];
            strcpy(t, jucatori[jocuri[joc_index].jucator2].nume);
            strcat(t, " castiga!\n");
            write(jucatori[jocuri[joc_index].jucator1].s, t, strlen(t));
            write(jucatori[jocuri[joc_index].jucator2].s, t, strlen(t));
            update_clasament(jucatori[jocuri[joc_index].jucator2].nume);
        }
        jucatori[jocuri[joc_index].jucator1].in_joc = 0;
        jucatori[jocuri[joc_index].jucator2].in_joc = 0;
        jucatori[jocuri[joc_index].jucator1].invitatie_trimisa = 0;
        jucatori[jocuri[joc_index].jucator2].invitatie_trimisa = 0;
        jocuri[joc_index].state = -1;
        jocuri[joc_index].turn = -1;
        jocuri[joc_index].jucator1 = -1;
        jocuri[joc_index].jucator2 = -1;
    }
}
int verif_username(char s[]){
    for(int i = 0; i < MAX_PLAYERS; i++){
        if(strcmp(s, jucatori[i].nume) == 0 && jucatori[i].online == 1)
            return 0;
    }
    return 1;
}
int main(){
    for(int i = 0; i < MAX_PLAYERS; i++){
        jucatori[i].nume[0] = '\0';
        jucatori[i].online = 0;
        jucatori[i].s = -1;
        jucatori[i].in_joc = 0;
        jucatori[i].adversar[0] = '\0';
        jucatori[i].invitatie[0] = '\0';
        jucatori[i].invitatie_trimisa = 0;
    }
    for(int i = 0; i < MAX_PLAYERS; i++){
        jocuri[i].jucator1 = -1;
        jocuri[i].jucator2 = -1;
        jocuri[i].turn = -1;
        jocuri[i].state = -1;
    }
    int sv = socket(AF_INET, SOCK_STREAM, 0);
    if(sv == -1){
        perror("eroare la socket");
        exit(1);
    }
    struct sockaddr_in adresa_sv;
    adresa_sv.sin_family = AF_INET;
    adresa_sv.sin_port = htons(1234);
    adresa_sv.sin_addr.s_addr = INADDR_ANY;
    if(bind(sv, (struct sockaddr*)&adresa_sv, sizeof(adresa_sv)) == -1){
        perror("eroare la bind");
        exit(1);
    }
    listen(sv, MAX_PLAYERS);
    while(1){
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sv, &readfds);
        int maxfd = sv;
        for(int i = 0; i < MAX_PLAYERS; i++){
            if(jucatori[i].s != -1){
                FD_SET(jucatori[i].s, &readfds);
                if(jucatori[i].s > maxfd){
                    maxfd = jucatori[i].s;
                }
            }
        }
        select(maxfd + 1, &readfds, NULL, NULL, NULL);
        if(FD_ISSET(sv, &readfds)){
            int a = accept(sv, NULL, NULL);
            for(int i = 0; i < MAX_PLAYERS; i++){
                if(jucatori[i].s == -1){
                    jucatori[i].s = a;
                    break;
                }
            }
        }
        for(int i = 0; i < MAX_PLAYERS; i++){
            int s = jucatori[i].s;
            if(s != -1 && FD_ISSET(s, &readfds)){
                char str[256];
                int n;
                n = read(s, str, sizeof(str) - 1);
                if(n <= 0){
                    close(s);
                    jucatori[i].s = -1;
                    jucatori[i].online = 0;
                    continue;
                }
                str[n] = '\0';
                printf("Serverul a primit de la client %s \n", str);
                int comanda_gasita = 0;
                if(strncmp(str, "login ", 6) == 0){
                    comanda_gasita = 1;
                    if(!verif_username(str + 6)){
                        char txt[256] = "Utilizatorul este deja conectat\n";
                        write(s, txt, strlen(txt));
                        continue;
                    }
                    else{
                        if(jucatori[i].nume[0] == '\0'){
                            strcpy(jucatori[i].nume, str + 6);
                        }
                        jucatori[i].online = 1;
                        char txt[256] = "V-ati logat cu succes\n";
                        write(s, txt, strlen(txt));
                    }
                }
                if(strncmp(str, "invite ", 7) == 0){
                    comanda_gasita = 1;
                    if(strcmp(str + 7, jucatori[i].nume) == 0){
                        char txt[256] = "Nu va puteti invita singur!\n";
                        write(jucatori[i].s, txt, strlen(txt));
                    }
                    else{
                        if(jucatori[i].invitatie_trimisa == 1){
                            char txt[256] = "Ati trimis deja o invitatie!\n";
                            write(jucatori[i].s, txt, strlen(txt));
                        }
                        else{
                            int g = 0;
                            for(int j = 0; j < MAX_PLAYERS; j++){
                                if(j != i && (strcmp(str + 7, jucatori[j].nume) == 0) && jucatori[j].online == 1 && jucatori[j].in_joc == 0 && jucatori[j].invitatie[0] == '\0'){
                                    g = 1;
                                    char txt[256] = "";
                                    strcat(txt, jucatori[i].nume);
                                    strcat(txt, " v-a invitat la joc. Scrieti accept ");
                                    strcat(txt, jucatori[i].nume);
                                    strcat(txt, " pentru a intra in joc\n");
                                    write(jucatori[j].s, txt, strlen(txt));
                                    char txt2[256] = "Invitatia a fost trimisa cu succes!\n";
                                    write(jucatori[i].s, txt2, strlen(txt2));
                                    strcpy(jucatori[j].invitatie, jucatori[i].nume);
                                    jucatori[i].invitatie_trimisa = 1;
                                    break;
                                }
                            }
                            if(g == 0){
                                char txt2[256] = "Invitatia nu a fost trimisa!\n";
                                write(jucatori[i].s, txt2, strlen(txt2));
                            }
                        }
                    }
                }
                if(strncmp(str, "accept ", 7) == 0){
                    comanda_gasita = 1;
                    int index = -1;
                    for(int j = 0; j < MAX_PLAYERS; j++){
                        if(strcmp(jucatori[j].nume, str + 7) == 0 && jucatori[j].online == 1) {
                            index = j;
                            break;
                        }
                    }
                    if(index != -1){
                        char txt2[256] = "Ati utilizat cu succes comanda accept!\n";
                        write(jucatori[i].s, txt2, strlen(txt2));
                        incepe_joc(i, index);
                    }
                    else{
                        char txt2[256] = "Comanda accept a esuat!\n";
                        write(jucatori[i].s, txt2, strlen(txt2));
                    }
                }
                if(strncmp(str, "clasament", 10) == 0){
                    comanda_gasita = 1;
                    FILE* f = fopen("clasament.txt", "r");
                    if(f == NULL){
                        char t[256] = "Eroare la fopen!\n";
                        write(jucatori[i].s, t, strlen(t));
                        continue;
                    }
                    else{
                        char line[256];
                        while(fgets(line, sizeof(line), f) != NULL){
                            write(jucatori[i].s, line, strlen(line));
                        }
                    }
                    fclose(f);
                }
                if(strncmp(str, "mutare ", 7) == 0 && jucatori[i].in_joc == 1){
                    comanda_gasita = 1;
                    int x = str[7] - '0';
                    int y = str[9] - '0';
                    int index_joc = -1;
                    for(int j = 0; j < MAX_PLAYERS; j++){
                        if((jocuri[j].jucator1 == i || jocuri[j].jucator2 == i) && jocuri[j].state == 0){
                            index_joc = j;
                            break;
                        }
                    }
                    move(index_joc, i, x, y);
                }
                if(comanda_gasita == 0){
                    char txt[256] = "Comanda gresita!\n";
                    write(s, txt, strlen(txt));
                }
            }
        }
    }
}

