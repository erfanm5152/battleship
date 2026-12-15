#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#define MAX_USER 100
#define MAX_PLAYER 1000
#define NAGHSHE 10
#define MAX_SIZE_KASHTI 5

typedef struct {
    int satr,soton;
}mokhtasat;

typedef struct keshti {
    int size;
    mokhtasat k[MAX_SIZE_KASHTI];
    char khod_kashti[MAX_SIZE_KASHTI];
    struct keshti *next;
}keshti;

typedef struct {
    char user[MAX_USER];
    int seke;
    keshti *head;
    char naghshe[NAGHSHE][NAGHSHE][2];
}player;

typedef struct {
    player bazikon1;
    player bazikon2;
    char tarikh[100];
    char saat[100];
    int nobat;
    int vaziyat_bazi;
}save;




void show11(void);
void print_linked_list(player bazikon);
///global متغیر های
int nobat;
save save_bazi;
player player1;
player player2;
player bot;
player player1_load;
player player2_load;

static bool interactive_console(void) {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) && _isatty(_fileno(stdout));
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

static void clear_screen(void) {
    if (!interactive_console()) {
        return;
    }
#ifdef _WIN32
    system("cls");
#else
    fputs("\033[2J\033[H", stdout);
    fflush(stdout);
#endif
}

static bool read_line(char *line, size_t capacity) {
    fflush(stdout);
    if (fgets(line, capacity, stdin) == NULL) {
        exit(ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS);
    }

    size_t length = strcspn(line, "\r\n");
    if (line[length] != '\0') {
        line[length] = '\0';
        return true;
    }

    int next = getchar();
    if (next == '\n' || next == EOF) {
        return true;
    }
    while (next != '\n' && next != EOF) {
        next = getchar();
    }
    return false;
}

static int read_number(void) {
    char line[64];
    for (;;) {
        if (read_line(line, sizeof(line))) {
            errno = 0;
            char *end;
            long result = strtol(line, &end, 10);
            if (end != line && errno == 0 && result >= INT_MIN && result <= INT_MAX) {
                while (isspace((unsigned char)*end)) {
                    end++;
                }
                if (*end == '\0') {
                    return (int)result;
                }
            }
        }
        printf("Enter a whole number: ");
    }
}

static void pause_screen(void) {
    if (interactive_console()) {
        char line[16];
        puts("Press Enter to continue...");
        read_line(line, sizeof(line));
    }
}


keshti *create_keshti(int size) {
    keshti *ship = calloc(1, sizeof(*ship));
    if (ship == NULL) {
        perror("Could not allocate a ship");
        exit(EXIT_FAILURE);
    }
    ship->size = size;
    for (int i = 0; i < size; i++) {
        ship->k[i] = (mokhtasat){-1, -1};
        ship->khod_kashti[i] = 'K';
    }
    return ship;
}

void sakhte_keshtiha(player*bazikon){
    bazikon->head=create_keshti(1);
    keshti *temp;
    keshti *curr=bazikon->head;
    for (int i = 0; i <3 ; i++,curr=curr->next) {
        temp=create_keshti(1);
        curr->next=temp;
    }
    for (int j = 0; j <3 ; j++,curr=curr->next) {
        temp=create_keshti(2);
        curr->next=temp;
    }
    for (int k = 0; k <2 ; k++,curr=curr->next) {
        temp=create_keshti(3);
        curr->next=temp;
    }
    temp=create_keshti(5);
    curr->next=temp;
}//برای ساخت لینک لیستی از کشتی های هر بازیکن

void print_naghshe(char naghshe[NAGHSHE][NAGHSHE][2],int n){
    printf("\\ ");
    for (int i = 0; i <10 ; i++) {
        printf("%d ",i);
    }
    printf("\n");
    for (int j = 0; j <NAGHSHE ; j++) {
        printf("%d ",j);
        for (int i = 0; i <NAGHSHE ; i++) {
            printf("%c ",naghshe[j][i][n]);
        }
        printf("\n");
    }
}

void create_board(player *bazikon){
    for (int i = 0; i <NAGHSHE ; i++) {
        for (int j = 0; j <NAGHSHE ; j++) {
            bazikon->naghshe[i][j][0]='-';
            bazikon->naghshe[i][j][1]='-';
        }
    }
}//ساخت صفحه خالی بازی




static int minimum(int a, int b) {
    return a < b ? a : b;
}

static bool on_board(int row, int column) {
    return row >= 0 && row < NAGHSHE && column >= 0 && column < NAGHSHE;
}

static bool can_place_ship(const player *owner, int start_row, int start_column,
                           int end_row, int end_column, int size) {
    if (!on_board(start_row, start_column) || !on_board(end_row, end_column)) {
        return false;
    }
    int height = abs(end_row - start_row);
    int width = abs(end_column - start_column);
    if ((height != 0 && width != 0) || height + width != size - 1) {
        return false;
    }
    int row = minimum(start_row, end_row);
    int column = minimum(start_column, end_column);
    for (int i = 0; i < size; i++) {
        if (owner->naghshe[row + (height ? i : 0)][column + (width ? i : 0)][0] != '-') {
            return false;
        }
    }
    return true;
}

void gharar_dadan_w_atraf_keshtiha(player*bazikon){
    for (int i = 0; i <NAGHSHE ; i++) {
        for (int j = 0; j <NAGHSHE ; j++) {
            if (bazikon->naghshe[i][j][0]=='K'){
                for (int k = i-1; k <i+2 ; k++) {
                    for (int l = j-1; l <j+2 ; l++) {
                        if (k<0||k>9||l<0||l>9||bazikon->naghshe[k][l][0]=='K'){ continue;}
                        else{bazikon->naghshe[k][l][0]='W';}
                    }
                }
            }
        }
    }
}



static void place_ship(player *owner, keshti *ship, int start_row, int start_column,
                       int end_row, int end_column) {
    int row = minimum(start_row, end_row);
    int column = minimum(start_column, end_column);
    for (int i = 0; i < ship->size; i++) {
        int r = row + (start_row != end_row ? i : 0);
        int c = column + (start_column != end_column ? i : 0);
        owner->naghshe[r][c][0] = 'K';
        ship->k[i] = (mokhtasat){r, c};
    }
    gharar_dadan_w_atraf_keshtiha(owner);
}

static void place_original_bot_fleet(player *owner) {
    /* Ship endpoints from the original coursework's bot data files. */
    static const int fleet[][4] = {
        {0, 0, 0, 0}, {9, 9, 9, 9}, {9, 0, 9, 0}, {0, 9, 0, 9},
        {5, 5, 6, 5}, {5, 0, 5, 1}, {7, 0, 7, 1},
        {9, 2, 9, 4}, {7, 7, 7, 9}, {3, 3, 7, 3}
    };
    create_board(owner);
    keshti *ship = owner->head;
    for (size_t i = 0; i < sizeof(fleet) / sizeof(fleet[0]); i++, ship = ship->next) {
        place_ship(owner, ship, fleet[i][0], fleet[i][1], fleet[i][2], fleet[i][3]);
    }
}

static void place_ships_automatically(player *owner) {
    for (int layout = 0; layout < 20; layout++) {
        create_board(owner);
        keshti *ship = owner->head;
        for (; ship != NULL; ship = ship->next) {
            bool placed = false;
            for (int attempt = 0; attempt < 400 && !placed; attempt++) {
                int row = rand() % NAGHSHE;
                int column = rand() % NAGHSHE;
                bool horizontal = rand() % 2;
                int end_row = row + (horizontal ? 0 : ship->size - 1);
                int end_column = column + (horizontal ? ship->size - 1 : 0);
                if (can_place_ship(owner, row, column, end_row, end_column, ship->size)) {
                    place_ship(owner, ship, row, column, end_row, end_column);
                    placed = true;
                }
            }
            if (!placed) {
                break;
            }
        }
        if (ship == NULL) {
            return;
        }
    }
    place_original_bot_fleet(owner);
}

void put_ships(player *owner) {
    int choice;
    do {
        show11();
        choice = read_number();
    } while (choice != 1 && choice != 2);
    clear_screen();
    if (choice == 1) {
        place_ships_automatically(owner);
        return;
    }

    for (keshti *ship = owner->head; ship != NULL; ship = ship->next) {
        for (;;) {
            print_naghshe(owner->naghshe, 0);
            printf("kashti be tol %d:\n", ship->size);
            printf(ship->size == 1 ? "\tsatr: " : "\tsatre ebteda: ");
            int row = read_number();
            printf(ship->size == 1 ? "\tsoton: " : "\tsoton ebteda: ");
            int column = read_number();
            int end_row = row;
            int end_column = column;
            if (ship->size > 1) {
                printf("\tsatre enteha: ");
                end_row = read_number();
                printf("\tsoton enteha: ");
                end_column = read_number();
            }
            clear_screen();
            if (can_place_ship(owner, row, column, end_row, end_column, ship->size)) {
                place_ship(owner, ship, row, column, end_row, end_column);
                break;
            }
            puts("in mahal ghabel jay gozari nist.");
        }
    }
}

void show(void) {
    printf("1. Play with a Friend\n"
           "2. Play with bot\n"
           "3. Load game\n"
           "4. Load last game\n"
           "5. Settings (placeholder)\n"
           "6. Score Board\n"
           "7. Exit\n");
}//منو اصلی
void show1(void) {
    printf("choose user\n"
           "\t1. choose from available users\n"
           "\t2. new user\n");
}//منو گزینه یک
void show11(void) {
    printf("2. put ships\n"
           "\t1. Auto\n"
           "\t2. Manual\n");
}//ادامه منو
void show5(void) {
    printf("\t1. ships \n"
           "\t2. map size\n"
           "\t3. theme (bonus)\n");
}//منو تنطیمات



static bool available_name(FILE *users, const char *name) {
    if (name[strspn(name, " \t")] == '\0' || strcmp(name, "BOT") == 0) {
        return false;
    }
    rewind(users);
    player record;
    while (fread(&record, sizeof(record), 1, users) == 1) {
        record.user[MAX_USER - 1] = '\0';
        if (strcmp(record.user, name) == 0) {
            return false;
        }
    }
    return true;
}

static player chose_user(FILE *users) {
    for (;;) {
        show1();
        int choice = read_number();
        clear_screen();
        if (choice == 1) {
            rewind(users);
            int i = 1;
            player record;
            printf("  %-30s %s\n", "USER", "SEKE");
            while (fread(&record, sizeof(record), 1, users) == 1) {
                record.user[MAX_USER - 1] = '\0';
                printf("%d)%-30s %d\n", i++, record.user, record.seke);
            }
            if (i == 1) {
                puts("No existing users. Create a new user first.");
                continue;
            }
            printf("adad user mored nadzar ra entekhab konid (baraye bargasht -1 ): \n");
            int selected = read_number();
            if (selected < 1 || selected >= i ||
                fseek(users, (long)(selected - 1) * (long)sizeof(record), SEEK_SET) != 0 ||
                fread(&record, sizeof(record), 1, users) != 1) {
                continue;
            }
            record.user[MAX_USER - 1] = '\0';
            record.head = NULL;
            return record;
        }
        if (choice == 2) {
            printf("new user: ");
            player record = {0};
            if (!read_line(record.user, sizeof(record.user)) ||
                !available_name(users, record.user)) {
                puts("Choose a non-empty, unique name (up to 99 characters; BOT is reserved).");
                continue;
            }
            if (fseek(users, 0, SEEK_END) != 0 ||
                fwrite(&record, sizeof(record), 1, users) != 1 || fflush(users) != 0) {
                perror("Could not create a user");
                exit(EXIT_FAILURE);
            }
            clear_screen();
            return record;
        }
    }
}

void play_with_friend(FILE*user){
    printf("first player:\n");
    player1=chose_user(user);
    create_board(&player1);
    sakhte_keshtiha(&player1);
    put_ships(&player1);
    print_naghshe(player1.naghshe,0);
    printf("naghshe player1: %s\n",player1.user);
    pause_screen();
    clear_screen();
    printf("second player:\n");
    lab5:
    player2=chose_user(user);
    if (strcmp(player1.user,player2.user)==0){
        printf("in user ghablan entekhab shode.\n"
               "user digari ra entekhab konid.\n");
        goto lab5;
    }
    create_board(&player2);
    sakhte_keshtiha(&player2);
    put_ships(&player2);
    print_naghshe(player2.naghshe,0);
    printf("naghshe player2: %s\n",player2.user);
    pause_screen();
    clear_screen();
}//برای ایجاد player1 و player2  در بازی دو نفره

void print_player(player bazikon){//برای دیباگ کردن
    puts(bazikon.user);
    printf("%d\n",bazikon.seke);
    printf("naghshe 0:\n");
    print_naghshe(bazikon.naghshe,0);
    printf("naghshe 1:\n");
    print_naghshe(bazikon.naghshe,1);
    print_linked_list(bazikon);

}

bool dorost_bodan_khone_entekhabi(player harif,int satr,int soton){
    if (satr>9||satr<0||soton>9||soton<0){return false;}
    if (harif.naghshe[satr][soton][1]=='S' || harif.naghshe[satr][soton][1]=='C'|| harif.naghshe[satr][soton][1]=='W'||harif.naghshe[satr][soton][1]=='x'){return false;}
    return true;
}
void ghara_dadan_W_dar_naghshe_harif(player*harif){
    for (int i = 0; i <NAGHSHE ; i++) {
        for (int j = 0; j <NAGHSHE ; j++) {
            if (harif->naghshe[i][j][1]=='C'){
                for (int k = i-1; k <i+2 ; k++) {
                    for (int l = j-1; l <j+2 ; l++) {
                        if (k<0||k>9||l<0||l>9||harif->naghshe[k][l][1]=='C'){ continue;}
                        else{harif->naghshe[k][l][1]='W';}
                    }
                }
            }
        }
    }
}

void print_linked_list(player bazikon){
    keshti *curr=bazikon.head;
    int i=1;
    while (curr!=NULL){
        printf("%d) %d ",i,curr->size);
        for (int j = 0; j <curr->size ; j++) {
            printf(" %d %d ! ",curr->k[j].satr,curr->k[j].soton);
        }
        printf("\n");
        i++;
        curr=curr->next;
    }
}///برای دیباگ کردن


void gharar_dadan_C_ha(player **harif, player *bazikon) {
    static const int score_by_size[] = {0, 25, 12, 8, 0, 5};
    keshti **next_ship = &(*harif)->head;
    while (*next_ship != NULL) {
        keshti *ship = *next_ship;
        int hits = 0;
        for (int i = 0; i < ship->size; i++) {
            mokhtasat cell = ship->k[i];
            hits += (*harif)->naghshe[cell.satr][cell.soton][1] == 'S';
        }
        if (hits != ship->size) {
            next_ship = &ship->next;
            continue;
        }
        for (int i = 0; i < ship->size; i++) {
            mokhtasat cell = ship->k[i];
            (*harif)->naghshe[cell.satr][cell.soton][1] = 'C';
        }
        bazikon->seke += score_by_size[ship->size];
        *next_ship = ship->next;
        free(ship);
    }
}

bool emal_taghir_dar_khane_entekhab_shode(player*harif ,int satr,int soton){//در صورتی که خانه انتخاب شده کشتی باشد true بر میگرداند.
    if (harif->naghshe[satr][soton][0]=='W'){
        harif->naghshe[satr][soton][1]='W';
        return false;
    }
    if (harif->naghshe[satr][soton][0]=='K'){
        harif->naghshe[satr][soton][1]='S';
        return true;
    }
    harif->naghshe[satr][soton][1]='x';
    return false;
}
int gameloop(player **bazikon1,player **bazikon2){//وضعیت بازی را نشان میدهد.
    player **bazikon,**harif;
    int satr,soton;
    bool a;
    while ((*bazikon1)->head!=NULL && (*bazikon2)->head!=NULL) {
        if (nobat % 2 == 0) {
            bazikon = bazikon1;
            harif = bazikon2;
        } else {
            bazikon = bazikon2;
            harif = bazikon1;
        }
        lab6:
        clear_screen();
        printf("*** BARAYE KHOROJ AZ BAZI -1 RA DAR SATR YA SOTON VARED KONID ***\n");
        print_naghshe((*harif)->naghshe,1);
        printf("user %s khanei ra entekhab konid :\n",(*bazikon)->user);
        printf("\tsatr: ");
        satr = read_number();
        if (satr==-1){return 10;}//ناتمام
        printf("\tsoton: ");
        soton = read_number();
        if (soton==-1){return 10;}//ناتمام
        if (dorost_bodan_khone_entekhabi(**harif,satr,soton)==false){
            printf("khone entekhab shode mojaz nist.\n"
                   "khane digari ra entekhab konid.\n");
            pause_screen();//برای نمایش درست
            goto lab6;
        }
        if ((a=emal_taghir_dar_khane_entekhab_shode(*harif,satr,soton)) == false){nobat++;}
        gharar_dadan_C_ha(harif,*bazikon);
        ghara_dadan_W_dar_naghshe_harif(*harif);
        print_naghshe((*harif)->naghshe,1);
        if (a==false){
            clear_screen();
            print_naghshe((*harif)->naghshe,1);
            pause_screen();
        }//برای نمایش
    }
    clear_screen();
    if ((*bazikon1)->head!=NULL){
        printf("%s barande shod!!!!!!\n"
               "tabrik.\n",(*bazikon1)->user);
        (*bazikon2)->seke=(*bazikon2)->seke/2;
        pause_screen();
        return 1;//پلیر 1 برده است
    }
    else{
        printf("%s barande shod!!!!!!\n"
               "tabrik.\n",(*bazikon2)->user);
        (*bazikon1)->seke=(*bazikon1)->seke/2;
        pause_screen();
        return 2;//پلیر 2 برده است
    }
}

mokhtasat entekhab_khane_bot(){
    mokhtasat a;
    a.satr=rand()%NAGHSHE;
    a.soton=rand()%NAGHSHE;
    return a;
}

int game_loop_bot(player**bazikon1,player**bazikon2){
    player **bazikon,**harif;
    bool a;
    clear_screen();
    int satr,soton;
    while ((*bazikon1)->head != NULL && (*bazikon2)->head != NULL) {
        if (nobat % 2 == 0) {
            bazikon = bazikon1;
            harif = bazikon2;
        }
        else {
            bazikon = bazikon2;
            harif = bazikon1;
        }
        if (strcmp((*bazikon)->user,"BOT")==0){
            lab8: ;
            mokhtasat hadaf;
            hadaf=entekhab_khane_bot();
            if (dorost_bodan_khone_entekhabi(**harif,hadaf.satr,hadaf.soton) == false){
                goto lab8;
            }
            if (emal_taghir_dar_khane_entekhab_shode(*harif,hadaf.satr,hadaf.soton) == false){nobat++;}
            gharar_dadan_C_ha(harif,*bazikon);
            ghara_dadan_W_dar_naghshe_harif(*harif);
            clear_screen();
            printf("entekhab bot: \n");
            print_naghshe((*harif)->naghshe,1);
            pause_screen();
        }
        else{
            lab9:
            clear_screen();
            printf("*** BARAYE KHOROJ AZ BAZI -1 RA DAR SATR YA SOTON VARED KONID ***\n");
            print_naghshe((*harif)->naghshe,1);
            printf("user %s khanei ra entekhab konid :\n",(*bazikon)->user);
            printf("\tsatr: ");
            satr = read_number();
            if (satr==-1){return 10;}//ناتمام
            printf("\tsoton: ");
            soton = read_number();
            if (soton==-1){return 10;}//ناتمام
            if (dorost_bodan_khone_entekhabi(**harif,satr,soton)==false){
                printf("khone entekhab shode mojaz nist.\n"
                       "khane digari ra entekhab konid.\n");
                pause_screen();
                goto lab9;
            }
            if ((a=emal_taghir_dar_khane_entekhab_shode(*harif,satr,soton)) == false){nobat++;}
            gharar_dadan_C_ha(harif,*bazikon);
            ghara_dadan_W_dar_naghshe_harif(*harif);
            print_naghshe((*harif)->naghshe,1);
            if (a==false){
                clear_screen();
                print_naghshe((*harif)->naghshe,1);
                pause_screen();
            }//برای نمایش
        }
    }
    clear_screen();
    if ((*bazikon1)->head!=NULL){
        printf("%s barande shod!!!!!!\n"
               "tabrik.\n",(*bazikon1)->user);
        (*bazikon2)->seke=(*bazikon2)->seke/2;
        pause_screen();
        return 1;//پلیر 1 برده است
    }
    else{
        printf("%s barande shod!!!!!!\n"
               "tabrik.\n",(*bazikon2)->user);
        (*bazikon1)->seke=(*bazikon1)->seke/2;
        pause_screen();
        return 2;//پلیر 2 (bot)برده است
    }
}


void print_game_list(save bazi){
    printf("player1: %s\tplayer2: %s\t TIME:%s \t DATE:%s\n",bazi.bazikon1.user,bazi.bazikon2.user,bazi.saat,bazi.tarikh);
    if (bazi.vaziyat_bazi != 10){
        printf("in bazi be payan reside.\t");
        if (bazi.vaziyat_bazi==1){
            printf("%s barande shode ast.\n",bazi.bazikon1.user);
        }
        else{
            printf("%s barande shode ast.\n",bazi.bazikon2.user);
        }
    }
    else{
        if (bazi.nobat%2==0){printf("nobat %s ast\n",bazi.bazikon1.user);}
        else{printf("nobat %s ast.\n",bazi.bazikon2.user);}
    }

}

int print_save_file(FILE*fsave){//شماره آخرین بازی را بر میگرداند.
    save a;
    int i=1;
    rewind(fsave);
    while (fread(&a,sizeof(save),1,fsave)>0){
        printf("%d)",i);
        print_game_list(a);
        i++;
    }
    return i-1;
}


save entekhab_bazi(FILE*fsave,int n){
    save a;
    fseek(fsave,(n-1)*sizeof(save),SEEK_SET);
    fread(&a,sizeof(save),1,fsave);
    return a;
}


void save_linked_list(FILE*fkeshti1,player bazikon1){
    keshti a;
    a.size=0;
    keshti *curr1 = bazikon1.head;
    fseek(fkeshti1,0,SEEK_END);
    fwrite(&a,sizeof(keshti),1,fkeshti1);
    while (curr1!=NULL){
        a = *curr1;
        fwrite(&a,sizeof(keshti),1,fkeshti1);
        curr1=curr1->next;
    }
}

void match_kardan_linkedlist_az_file(FILE*fkeshti,player*bazikon,int adad){
    int k=0;
    keshti a;
    bazikon->head=create_keshti(0);
    keshti *curr=bazikon->head;
    while (k!=adad){
        fread(&a,sizeof(keshti),1,fkeshti);
        if (a.size == 0){k++;}
    }
    while (fread(&a,sizeof(keshti),1,fkeshti)>0 ){
        if (a.size==0){ break;}
        keshti *temp=create_keshti(a.size);
        if (temp==NULL){exit(-1);}
        for (int i = 0; i <a.size ; i++) {
            temp->k[i]=a.k[i];
        }
        curr->next=temp;
        curr=curr->next;
    }
    bazikon->head=bazikon->head->next;
}

void print_file(FILE*fkeshti){
    keshti a;
    while (fread(&a,sizeof(keshti),1,fkeshti)>0){
        printf("%d ",a.size);
        for (int i = 0; i <a.size ; i++) {
            printf("%d %d ! ",a.k[i].satr,a.k[i].soton);
        }
        printf("\n");
    }
}

void save_kardan(FILE*fsave,player bazikon1,player bazikon2){
    save_bazi.bazikon1=bazikon1;
    save_bazi.bazikon2=bazikon2;
    save_bazi.nobat=nobat;
    strcpy(save_bazi.saat,__TIME__);
    strcpy(save_bazi.tarikh,__DATE__);
    fseek(fsave,0,SEEK_END);
    fwrite(&save_bazi,sizeof(save),1,fsave);
}

void update_user(FILE *fuser,player *bazikon){/// مشکل دارد
    player temp;
    fclose(fuser);
    fuser=fopen("user.bin","r+b");
    if (fuser==NULL){exit(-100);}
    int i=0;
    fread(&temp,sizeof(temp),1,fuser);
    while (strcmp(temp.user,bazikon->user)!=0){
        fread(&temp,sizeof(temp),1,fuser);
        i++;
    }
    bazikon->seke+=temp.seke;
    fseek(fuser,i*sizeof(player),SEEK_SET);
    fwrite(bazikon,sizeof(player),1,fuser);
    bazikon->seke=0;
    fclose(fuser);
}

int compare(const void*i1,const void*i2){
    player a= *((const player*)i1);
    player b= *((const player*)i2);
    return a.seke>b.seke?-1:(a.seke==b.seke)?0:1;
}

void score_board(FILE*fuser){
    player a[MAX_PLAYER];
    player temp;
    rewind(fuser);
    int i=0;
    while (fread(&temp,sizeof(player),1,fuser)>0){
        a[i]=temp;
        i++;
    }
    qsort(a,i,sizeof(player),compare);
    printf("   %-30s %s\n","USER","SEKE");
    for (int j = 0; j <i ; j++) {
        printf("%d) %-30s %d\n",j+1,a[j].user,a[j].seke);
    }
    printf("\n\n\n\n");
}

int main(void) {
    srand((unsigned)time(NULL));
    lab:  ;
    clear_screen();
    FILE *fuser=fopen("user.bin","a+b");
    FILE *fsave=fopen("save.bin","a+b");
    FILE *fsave_tamam=fopen("save tamam.bin","a+b");
    FILE *fkeshti1=fopen("fkeshti1.bin","a+b");
    FILE *fkeshti2=fopen("fkeshti2.bin","a+b");
    if (fuser==NULL||fsave==NULL||fsave_tamam==NULL||fkeshti1==NULL||fkeshti2==NULL){exit(-100);}
    show();
    save a;//برای چک کردن خالی بودن فایل save
    int adad_switch;
    int adad_akharin_bazi;
    adad_switch = read_number();
    clear_screen();
    switch (adad_switch) {
        case 1:
            nobat = 0;
            play_with_friend(fuser);
            player *player11=&player1;
            player *player22=&player2;
            player1.seke=0;
            player2.seke=0;
            save_bazi.vaziyat_bazi=gameloop(&player11,&player22);
            if (save_bazi.vaziyat_bazi == 10){
                save_kardan(fsave,player1,player2);
                fseek(fkeshti2,0,SEEK_END);
                save_linked_list(fkeshti1,player1);
                save_linked_list(fkeshti2,player2);
            }
            else{
                save_kardan(fsave_tamam,player1,player2);
                update_user(fuser,&player1);
                update_user(fuser,&player2);
                //اپدیت سکه ها
            }
            break;
        case 2:
            nobat = 0;
            strcpy(bot.user,"BOT");
            bot.seke = 0;
            sakhte_keshtiha(&bot);
            place_original_bot_fleet(&bot);
            player1=chose_user(fuser);
            player1.seke=0;
            create_board(&player1);
            sakhte_keshtiha(&player1);
            put_ships(&player1);
            player *player111=&player1;
            player *player222=&bot;
            save_bazi.vaziyat_bazi=game_loop_bot(&player111,&player222);
            if (save_bazi.vaziyat_bazi == 10){
                save_kardan(fsave,player1,bot);
                save_linked_list(fkeshti1,player1);
                save_linked_list(fkeshti2,bot);
            }
            else{
                save_kardan(fsave_tamam,player1,player2);
                update_user(fuser,&player1);
//                update_user(fuser,&bot);
                //اپدیت سکه ها
            }
            break;
        case 3:
        lab7:
            if (fread(&a,sizeof(save),1,fsave)<1){
                printf("savei vojod nadarad.\n");
                pause_screen();
                goto lab;
            }
            print_save_file(fsave);
            printf("shomare bazi morede nazar ra vared konid(baraye bargasht -1 ra vared konid): \n");
            adad_switch = read_number();
            if (adad_switch==-1){ goto lab;}
            save_bazi=entekhab_bazi(fsave,adad_switch);
            if (save_bazi.vaziyat_bazi!=10){
                printf("in bazi be payan reside ast.\n"
                       "bazi digari ra entekhab konid.\n");
                goto lab7;
            }
            player1_load=save_bazi.bazikon1;
            player2_load=save_bazi.bazikon2;
            nobat=save_bazi.nobat;
            match_kardan_linkedlist_az_file(fkeshti1,&player1_load,adad_switch);
            match_kardan_linkedlist_az_file(fkeshti2,&player2_load,adad_switch);
            player *player11_load = &player1_load;
            player *player22_load = &player2_load;
//            fclose(fsave);
//            FILE *fsave=fopen("save.bin","a+b");
            fseek(fsave,0,SEEK_END);
            if (strcmp(player2_load.user,"BOT")==0){
                save_bazi.vaziyat_bazi=game_loop_bot(&player11_load,&player22_load);
            }
            else {
                save_bazi.vaziyat_bazi = gameloop(&player11_load, &player22_load);
            }
            if (save_bazi.vaziyat_bazi == 10){
                save_kardan(fsave,player1_load,player2_load);
                save_linked_list(fkeshti1,player1_load);
                save_linked_list(fkeshti2,player2_load);
            }
            else{
                save_kardan(fsave_tamam,player1_load,player2_load);
                update_user(fuser,&player1_load);
                if (strcmp(player2_load.user,"BOT")!=0) {
                    update_user(fuser, &player2_load);
                }
                //اپدیته سکه ها
            }
            break;
        case 4://load last game
            if (fread(&a,sizeof(save),1,fsave)<1){
                printf("savei vojod nadarad.\n");
                pause_screen();
                goto lab;
            }
            adad_akharin_bazi=print_save_file(fsave);
            save_bazi=entekhab_bazi(fsave,adad_akharin_bazi);
//            if (save_bazi.vaziyat_bazi!=10){
//                printf("in bazi be payan reside ast.\n"
//                       "bazi digari ra entekhab konid.\n");
//                goto lab7;
//            }
            player1_load=save_bazi.bazikon1;
            player2_load=save_bazi.bazikon2;
            nobat=save_bazi.nobat;

            match_kardan_linkedlist_az_file(fkeshti1,&player1_load,adad_akharin_bazi);
            match_kardan_linkedlist_az_file(fkeshti2,&player2_load,adad_akharin_bazi);
            player11_load = &player1_load;
            player22_load = &player2_load;
//            fclose(fsave);
//            FILE *fsave=fopen("save.bin","a+b");
            fseek(fsave,0,SEEK_END);
            if (strcmp(player2_load.user,"BOT")==0){
                save_bazi.vaziyat_bazi=game_loop_bot(&player11_load,&player22_load);
            }
            else {
                save_bazi.vaziyat_bazi = gameloop(&player11_load, &player22_load);
            }
            if (save_bazi.vaziyat_bazi == 10){
                save_kardan(fsave,player1_load,player2_load);
                save_linked_list(fkeshti1,player1_load);
                save_linked_list(fkeshti2,player2_load);
            }
            else{
                save_kardan(fsave_tamam,player1_load,player2_load);
                update_user(fuser,&player1_load);

                if (strcmp(player2_load.user,"BOT")!=0) {
                    update_user(fuser, &player2_load);
                }
                //اپدیته سکه ها
            }
            break;
        case 5://setting
            show5();
            pause_screen();
            break;
        case 6://scoreboard
            score_board(fuser);
            printf("tarikhche bazihaye tamam shode: \n");
            print_save_file(fsave_tamam);
            printf("\n\n\n\n");
            pause_screen();
            break;
        case 7: //exit
            exit(10);

    }
    fclose(fkeshti1);
    fclose(fkeshti2);
    fclose(fsave_tamam);
    fclose(fuser);
    fclose(fsave);
    goto lab;
}