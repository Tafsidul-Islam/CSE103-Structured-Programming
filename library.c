/*
 * =======================================================
 *           LIBRARY MANAGEMENT SYSTEM v2.0
 *           CSV Storage | Full Featured
 * =======================================================
 *
 *  FILES AUTO-CREATED:
 *    books.csv    - Book catalog + search tracking
 *    members.csv  - Member registry
 *    issued.csv   - Active issue records
 *    history.csv  - Return history log
 *    fines.csv    - Fine records
 *
 *  FEATURES:
 *    - Add / View / Search / Delete / Update Books
 *    - Search count tracking per book
 *    - Add / View / Update / Remove Members
 *    - Issue / Return Books with due dates
 *    - Overdue detection & Fine calculation
 *    - Return History Log
 *    - Book availability check
 *    - Member issue history
 *    - Top searched books report
 *    - Statistics dashboard
 *    - Fine payment tracking
 *
 * =======================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* Limits */
#define MAX_BOOKS    1000
#define MAX_MEMBERS  1000
#define MAX_ISSUED   1000
#define MAX_HISTORY  5000
#define MAX_FINES    2000
#define MAX_STR      120

/* Files */
#define BOOKS_FILE   "books.csv"
#define MEMBERS_FILE "members.csv"
#define ISSUED_FILE  "issued.csv"
#define HISTORY_FILE "history.csv"
#define FINES_FILE   "fines.csv"

#define FINE_PER_DAY 5
#define MAX_DAYS     14

/* ===== STRUCTS ===== */
typedef struct {
    int  id;
    char title[MAX_STR];
    char author[MAX_STR];
    char genre[MAX_STR];
    char publisher[MAX_STR];
    int  year;
    int  quantity;
    int  total_issued;
    int  search_count;
} Book;

typedef struct {
    int  id;
    char name[MAX_STR];
    char phone[MAX_STR];
    char email[MAX_STR];
    char address[MAX_STR];
    char join_date[MAX_STR];
    int  active_issues;
    int  total_issued;
} Member;

typedef struct {
    int  issue_id;
    int  book_id;
    int  member_id;
    char book_title[MAX_STR];
    char member_name[MAX_STR];
    char issue_date[MAX_STR];
    char due_date[MAX_STR];
    int  days_allowed;
} Issued;

typedef struct {
    int  history_id;
    int  book_id;
    int  member_id;
    char book_title[MAX_STR];
    char member_name[MAX_STR];
    char issue_date[MAX_STR];
    char return_date[MAX_STR];
    int  days_kept;
    int  fine_charged;
} History;

typedef struct {
    int  fine_id;
    int  member_id;
    int  book_id;
    char member_name[MAX_STR];
    char book_title[MAX_STR];
    int  amount;
    int  paid;
    char date[MAX_STR];
} Fine;

/* Global arrays */
Book    books[MAX_BOOKS];
Member  members[MAX_MEMBERS];
Issued  issued_list[MAX_ISSUED];
History history[MAX_HISTORY];
Fine    fines[MAX_FINES];

int book_count    = 0;
int member_count  = 0;
int issued_count  = 0;
int history_count = 0;
int fine_count    = 0;

/* ===== UTILITY ===== */
void trim(char *s) {
    int i, start = 0, end = (int)strlen(s) - 1;
    while (start <= end && isspace((unsigned char)s[start])) start++;
    while (end >= start && isspace((unsigned char)s[end]))   end--;
    for (i = 0; i <= end - start; i++) s[i] = s[i + start];
    s[i] = '\0';
}

void read_line(char *buf, int size) {
    if (fgets(buf, size, stdin))
        buf[strcspn(buf, "\r\n")] = '\0';
}

int str_icontains(const char *hay, const char *ndl) {
    char h[MAX_STR * 2], n[MAX_STR];
    int i;
    for (i = 0; hay[i] && i < (int)sizeof(h)-1; i++) h[i] = tolower((unsigned char)hay[i]);
    h[i] = '\0';
    for (i = 0; ndl[i] && i < (int)sizeof(n)-1; i++) n[i] = tolower((unsigned char)ndl[i]);
    n[i] = '\0';
    return strstr(h, n) != NULL;
}

void get_today(char *buf) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    sprintf(buf, "%02d-%02d-%04d",
        tm_info->tm_mday, tm_info->tm_mon+1, tm_info->tm_year+1900);
}

int parse_date(const char *s, int *d, int *m, int *y) {
    if (strlen(s) < 10) return 0;
    char tmp[11]; strncpy(tmp, s, 10); tmp[10] = '\0';
    return sscanf(tmp, "%d-%d-%d", d, m, y) == 3;
}

int days_between(const char *d1, const char *d2) {
    int day1,mon1,yr1, day2,mon2,yr2;
    if (!parse_date(d1,&day1,&mon1,&yr1)) return 0;
    if (!parse_date(d2,&day2,&mon2,&yr2)) return 0;
    long jdn1 = (1461L*(yr1+4800+(mon1-14)/12))/4 + (367L*(mon1-2-12*((mon1-14)/12)))/12
                - (3*((yr1+4900+(mon1-14)/12)/100))/4 + day1 - 32075;
    long jdn2 = (1461L*(yr2+4800+(mon2-14)/12))/4 + (367L*(mon2-2-12*((mon2-14)/12)))/12
                - (3*((yr2+4900+(mon2-14)/12)/100))/4 + day2 - 32075;
    return (int)(jdn2 - jdn1);
}

void add_days_to_date(const char *src, int n, char *dest) {
    int d, m, y;
    if (!parse_date(src, &d, &m, &y)) { strcpy(dest, src); return; }
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d + n;
    mktime(&t);
    sprintf(dest, "%02d-%02d-%04d", t.tm_mday, t.tm_mon+1, t.tm_year+1900);
}

void print_line(char c, int n) {
    int i; for(i=0;i<n;i++) putchar(c); putchar('\n');
}

void print_header(const char *title) {
    printf("\n"); print_line('=', 56);
    printf("   %s\n", title); print_line('=', 56);
}

/* ===== CSV PARSER ===== */
char *csv_read_field(char *src, char *dest, int max) {
    int i = 0;
    if (!src || *src == '\0') { dest[0]='\0'; return NULL; }
    if (*src == '"') {
        src++;
        while (*src) {
            if (*src == '"' && *(src+1) == '"') { if(i<max-1) dest[i++]='"'; src+=2; }
            else if (*src == '"') { src++; break; }
            else { if(i<max-1) dest[i++]=*src; src++; }
        }
        if (*src == ',') src++;
    } else {
        while (*src && *src != ',' && *src != '\n' && *src != '\r') {
            if(i<max-1) dest[i++]=*src++; else src++;
        }
        if (*src == ',') src++;
    }
    dest[i] = '\0';
    return src;
}

/* ===== SAVE / LOAD: BOOKS ===== */
void save_books() {
    FILE *f = fopen(BOOKS_FILE, "w"); if(!f) return;
    fprintf(f, "ID,Title,Author,Genre,Publisher,Year,Quantity,TotalIssued,SearchCount\n");
    int i;
    for(i=0;i<book_count;i++)
        fprintf(f, "%d,\"%s\",\"%s\",\"%s\",\"%s\",%d,%d,%d,%d\n",
            books[i].id,books[i].title,books[i].author,books[i].genre,
            books[i].publisher,books[i].year,books[i].quantity,
            books[i].total_issued,books[i].search_count);
    fclose(f);
}

void load_books() {
    FILE *f = fopen(BOOKS_FILE, "r"); if(!f) return;
    char line[1024]; fgets(line, sizeof(line), f);
    while(fgets(line, sizeof(line), f) && book_count < MAX_BOOKS) {
        line[strcspn(line,"\r\n")] = '\0';
        char id_s[16],yr_s[16],qty_s[16],ti_s[16],sc_s[16]; char *p = line;
        p=csv_read_field(p,id_s,16);
        p=csv_read_field(p,books[book_count].title,MAX_STR);
        p=csv_read_field(p,books[book_count].author,MAX_STR);
        p=csv_read_field(p,books[book_count].genre,MAX_STR);
        p=csv_read_field(p,books[book_count].publisher,MAX_STR);
        p=csv_read_field(p,yr_s,16); p=csv_read_field(p,qty_s,16);
        p=csv_read_field(p,ti_s,16); p=csv_read_field(p,sc_s,16);
        books[book_count].id=atoi(id_s); books[book_count].year=atoi(yr_s);
        books[book_count].quantity=atoi(qty_s); books[book_count].total_issued=atoi(ti_s);
        books[book_count].search_count=atoi(sc_s); book_count++;
    }
    fclose(f);
}

/* ===== SAVE / LOAD: MEMBERS ===== */
void save_members() {
    FILE *f = fopen(MEMBERS_FILE, "w"); if(!f) return;
    fprintf(f,"ID,Name,Phone,Email,Address,JoinDate,ActiveIssues,TotalIssued\n");
    int i;
    for(i=0;i<member_count;i++)
        fprintf(f,"%d,\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",%d,%d\n",
            members[i].id,members[i].name,members[i].phone,members[i].email,
            members[i].address,members[i].join_date,
            members[i].active_issues,members[i].total_issued);
    fclose(f);
}

void load_members() {
    FILE *f = fopen(MEMBERS_FILE, "r"); if(!f) return;
    char line[1024]; fgets(line, sizeof(line), f);
    while(fgets(line, sizeof(line), f) && member_count < MAX_MEMBERS) {
        line[strcspn(line,"\r\n")] = '\0';
        char id_s[16],ai_s[16],ti_s[16]; char *p = line;
        p=csv_read_field(p,id_s,16);
        p=csv_read_field(p,members[member_count].name,MAX_STR);
        p=csv_read_field(p,members[member_count].phone,MAX_STR);
        p=csv_read_field(p,members[member_count].email,MAX_STR);
        p=csv_read_field(p,members[member_count].address,MAX_STR);
        p=csv_read_field(p,members[member_count].join_date,MAX_STR);
        p=csv_read_field(p,ai_s,16); p=csv_read_field(p,ti_s,16);
        members[member_count].id=atoi(id_s);
        members[member_count].active_issues=atoi(ai_s);
        members[member_count].total_issued=atoi(ti_s);
        member_count++;
    }
    fclose(f);
}

/* ===== SAVE / LOAD: ISSUED ===== */
void save_issued() {
    FILE *f = fopen(ISSUED_FILE, "w"); if(!f) return;
    fprintf(f,"IssueID,BookID,MemberID,BookTitle,MemberName,IssueDate,DueDate,DaysAllowed\n");
    int i;
    for(i=0;i<issued_count;i++)
        fprintf(f,"%d,%d,%d,\"%s\",\"%s\",\"%s\",\"%s\",%d\n",
            issued_list[i].issue_id,issued_list[i].book_id,issued_list[i].member_id,
            issued_list[i].book_title,issued_list[i].member_name,
            issued_list[i].issue_date,issued_list[i].due_date,issued_list[i].days_allowed);
    fclose(f);
}

void load_issued() {
    FILE *f = fopen(ISSUED_FILE, "r"); if(!f) return;
    char line[1024]; fgets(line, sizeof(line), f);
    while(fgets(line, sizeof(line), f) && issued_count < MAX_ISSUED) {
        line[strcspn(line,"\r\n")] = '\0';
        char iid[16],bid[16],mid[16],da[16]; char *p = line;
        p=csv_read_field(p,iid,16); p=csv_read_field(p,bid,16); p=csv_read_field(p,mid,16);
        p=csv_read_field(p,issued_list[issued_count].book_title,MAX_STR);
        p=csv_read_field(p,issued_list[issued_count].member_name,MAX_STR);
        p=csv_read_field(p,issued_list[issued_count].issue_date,MAX_STR);
        p=csv_read_field(p,issued_list[issued_count].due_date,MAX_STR);
        p=csv_read_field(p,da,16);
        issued_list[issued_count].issue_id=atoi(iid);
        issued_list[issued_count].book_id=atoi(bid);
        issued_list[issued_count].member_id=atoi(mid);
        issued_list[issued_count].days_allowed=atoi(da);
        issued_count++;
    }
    fclose(f);
}

/* ===== SAVE / LOAD: HISTORY ===== */
void save_history() {
    FILE *f = fopen(HISTORY_FILE, "w"); if(!f) return;
    fprintf(f,"HistoryID,BookID,MemberID,BookTitle,MemberName,IssueDate,ReturnDate,DaysKept,FineCharged\n");
    int i;
    for(i=0;i<history_count;i++)
        fprintf(f,"%d,%d,%d,\"%s\",\"%s\",\"%s\",\"%s\",%d,%d\n",
            history[i].history_id,history[i].book_id,history[i].member_id,
            history[i].book_title,history[i].member_name,
            history[i].issue_date,history[i].return_date,
            history[i].days_kept,history[i].fine_charged);
    fclose(f);
}

void load_history() {
    FILE *f = fopen(HISTORY_FILE, "r"); if(!f) return;
    char line[1024]; fgets(line, sizeof(line), f);
    while(fgets(line, sizeof(line), f) && history_count < MAX_HISTORY) {
        line[strcspn(line,"\r\n")] = '\0';
        char hid[16],bid[16],mid[16],dk[16],fc[16]; char *p = line;
        p=csv_read_field(p,hid,16); p=csv_read_field(p,bid,16); p=csv_read_field(p,mid,16);
        p=csv_read_field(p,history[history_count].book_title,MAX_STR);
        p=csv_read_field(p,history[history_count].member_name,MAX_STR);
        p=csv_read_field(p,history[history_count].issue_date,MAX_STR);
        p=csv_read_field(p,history[history_count].return_date,MAX_STR);
        p=csv_read_field(p,dk,16); p=csv_read_field(p,fc,16);
        history[history_count].history_id=atoi(hid);
        history[history_count].book_id=atoi(bid);
        history[history_count].member_id=atoi(mid);
        history[history_count].days_kept=atoi(dk);
        history[history_count].fine_charged=atoi(fc);
        history_count++;
    }
    fclose(f);
}

/* ===== SAVE / LOAD: FINES ===== */
void save_fines() {
    FILE *f = fopen(FINES_FILE, "w"); if(!f) return;
    fprintf(f,"FineID,MemberID,BookID,MemberName,BookTitle,Amount,Paid,Date\n");
    int i;
    for(i=0;i<fine_count;i++)
        fprintf(f,"%d,%d,%d,\"%s\",\"%s\",%d,%d,\"%s\"\n",
            fines[i].fine_id,fines[i].member_id,fines[i].book_id,
            fines[i].member_name,fines[i].book_title,
            fines[i].amount,fines[i].paid,fines[i].date);
    fclose(f);
}

void load_fines() {
    FILE *f = fopen(FINES_FILE, "r"); if(!f) return;
    char line[1024]; fgets(line, sizeof(line), f);
    while(fgets(line, sizeof(line), f) && fine_count < MAX_FINES) {
        line[strcspn(line,"\r\n")] = '\0';
        char fid[16],mid[16],bid[16],amt[16],paid[16]; char *p = line;
        p=csv_read_field(p,fid,16); p=csv_read_field(p,mid,16); p=csv_read_field(p,bid,16);
        p=csv_read_field(p,fines[fine_count].member_name,MAX_STR);
        p=csv_read_field(p,fines[fine_count].book_title,MAX_STR);
        p=csv_read_field(p,amt,16); p=csv_read_field(p,paid,16);
        p=csv_read_field(p,fines[fine_count].date,MAX_STR);
        fines[fine_count].fine_id=atoi(fid); fines[fine_count].member_id=atoi(mid);
        fines[fine_count].book_id=atoi(bid); fines[fine_count].amount=atoi(amt);
        fines[fine_count].paid=atoi(paid); fine_count++;
    }
    fclose(f);
}

/* ===== ID GENERATORS ===== */
int next_book_id()    { int m=0,i; for(i=0;i<book_count;i++)    if(books[i].id>m)              m=books[i].id;            return m+1; }
int next_member_id()  { int m=0,i; for(i=0;i<member_count;i++)  if(members[i].id>m)             m=members[i].id;          return m+1; }
int next_issue_id()   { int m=0,i; for(i=0;i<issued_count;i++)  if(issued_list[i].issue_id>m)   m=issued_list[i].issue_id; return m+1; }
int next_history_id() { int m=0,i; for(i=0;i<history_count;i++) if(history[i].history_id>m)     m=history[i].history_id;  return m+1; }
int next_fine_id()    { int m=0,i; for(i=0;i<fine_count;i++)    if(fines[i].fine_id>m)          m=fines[i].fine_id;       return m+1; }

Book   *find_book(int id)   { int i; for(i=0;i<book_count;i++)   if(books[i].id==id)   return &books[i];   return NULL; }
Member *find_member(int id) { int i; for(i=0;i<member_count;i++) if(members[i].id==id) return &members[i]; return NULL; }

/* ===== BOOK FEATURES ===== */

void add_book() {
    char tmp[16];
    print_header("ADD NEW BOOK");
    if(book_count >= MAX_BOOKS) { printf("[!] Storage full.\n"); return; }
    Book b; memset(&b, 0, sizeof(b)); b.id = next_book_id();
    printf("Title     : "); read_line(b.title,    MAX_STR); trim(b.title);
    printf("Author    : "); read_line(b.author,   MAX_STR); trim(b.author);
    printf("Genre     : "); read_line(b.genre,    MAX_STR); trim(b.genre);
    printf("Publisher : "); read_line(b.publisher,MAX_STR); trim(b.publisher);
    printf("Pub. Year : "); read_line(tmp,16); b.year = atoi(tmp);
    printf("Quantity  : "); read_line(tmp,16); b.quantity = atoi(tmp);
    if(strlen(b.title)==0) { printf("[!] Title cannot be empty.\n"); return; }
    if(b.quantity <= 0)    { printf("[!] Quantity must be > 0.\n"); return; }
    books[book_count++] = b; save_books();
    printf("\n[+] Book added! ID = B%03d\n", b.id);
}

void view_books() {
    int i;
    print_header("BOOK CATALOG");
    if(book_count == 0) { printf("  No books in catalog.\n"); return; }
    printf("%-6s %-32s %-22s %-12s %-5s %-4s %-8s\n",
        "ID","Title","Author","Genre","Year","Qty","Searched");
    print_line('-', 93);
    for(i=0;i<book_count;i++)
        printf("B%-5d %-32.32s %-22.22s %-12.12s %-5d %-4d %-8d\n",
            books[i].id,books[i].title,books[i].author,
            books[i].genre,books[i].year,books[i].quantity,books[i].search_count);
    print_line('-', 93);
    printf("Total: %d book(s)\n", book_count);
}

void search_book() {
    int i, found = 0;
    print_header("SEARCH BOOKS");
    printf("Keyword (title / author / genre / publisher): ");
    char kw[MAX_STR]; read_line(kw,MAX_STR); trim(kw);
    if(strlen(kw)==0) { printf("[!] Empty keyword.\n"); return; }
    printf("\n%-6s %-32s %-22s %-12s %-5s %-4s %-8s\n",
        "ID","Title","Author","Genre","Year","Qty","Searched");
    print_line('-', 93);
    for(i=0;i<book_count;i++) {
        if(str_icontains(books[i].title,kw)||str_icontains(books[i].author,kw)||
           str_icontains(books[i].genre,kw)||str_icontains(books[i].publisher,kw)) {
            books[i].search_count++;
            printf("B%-5d %-32.32s %-22.22s %-12.12s %-5d %-4d %-8d\n",
                books[i].id,books[i].title,books[i].author,
                books[i].genre,books[i].year,books[i].quantity,books[i].search_count);
            found++;
        }
    }
    if(!found) printf("  No results for '%s'.\n", kw);
    else { printf("\nFound %d result(s). Search counts saved.\n", found); save_books(); }
}

void delete_book() {
    int i;
    print_header("DELETE BOOK");
    view_books(); if(book_count == 0) return;
    printf("\nEnter Book ID: ");
    char tmp[16]; read_line(tmp,16); int id = atoi(tmp);
    for(i=0;i<issued_count;i++) {
        if(issued_list[i].book_id == id) {
            printf("[!] Cannot delete - issued to '%s' (Issue #%d).\n",
                issued_list[i].member_name, issued_list[i].issue_id); return;
        }
    }
    for(i=0;i<book_count;i++) {
        if(books[i].id == id) {
            printf("Delete '%s'? (y/n): ", books[i].title);
            char c[4]; read_line(c,4);
            if(tolower(c[0]) != 'y') { printf("Cancelled.\n"); return; }
            int j; for(j=i;j<book_count-1;j++) books[j]=books[j+1];
            book_count--; save_books();
            printf("[+] Book deleted.\n"); return;
        }
    }
    printf("[!] Book ID %d not found.\n", id);
}

void update_book() {
    char buf[MAX_STR];
    print_header("UPDATE BOOK");
    view_books(); if(book_count == 0) return;
    printf("\nEnter Book ID to update: ");
    char tmp[16]; read_line(tmp,16); int id = atoi(tmp);
    Book *b = find_book(id);
    if(!b) { printf("[!] Book not found.\n"); return; }
    printf("-- Leave blank to keep current value --\n");
    printf("Title     [%s]: ", b->title);     read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(b->title,buf);
    printf("Author    [%s]: ", b->author);    read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(b->author,buf);
    printf("Genre     [%s]: ", b->genre);     read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(b->genre,buf);
    printf("Publisher [%s]: ", b->publisher); read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(b->publisher,buf);
    printf("Year      [%d]: ", b->year);      read_line(tmp,16); if(atoi(tmp)) b->year=atoi(tmp);
    printf("Quantity  [%d]: ", b->quantity);  read_line(tmp,16); if(atoi(tmp)) b->quantity=atoi(tmp);
    save_books();
    printf("[+] Book B%03d updated.\n", id);
}

void check_availability() {
    int i;
    print_header("CHECK BOOK AVAILABILITY");
    printf("Enter Book ID: ");
    char tmp[16]; read_line(tmp,16); int id = atoi(tmp);
    Book *b = find_book(id);
    if(!b) { printf("[!] Book not found.\n"); return; }
    printf("\n  Title     : %s\n",  b->title);
    printf("  Author    : %s\n",  b->author);
    printf("  Genre     : %s\n",  b->genre);
    printf("  Quantity  : %d\n",  b->quantity);
    printf("  Status    : %s\n",  b->quantity > 0 ? "** AVAILABLE **" : "-- NOT AVAILABLE --");
    if(b->quantity == 0) {
        printf("\n  Currently issued to:\n");
        for(i=0;i<issued_count;i++)
            if(issued_list[i].book_id == id)
                printf("    - %s  (Due: %s)\n", issued_list[i].member_name, issued_list[i].due_date);
    }
}

void search_count_report() {
    int i, j;
    print_header("MOST SEARCHED BOOKS");
    if(book_count == 0) { printf("  No books.\n"); return; }
    Book sorted[MAX_BOOKS];
    memcpy(sorted, books, sizeof(Book)*book_count);
    for(i=0;i<book_count-1;i++)
        for(j=i+1;j<book_count;j++)
            if(sorted[j].search_count > sorted[i].search_count) {
                Book t=sorted[i]; sorted[i]=sorted[j]; sorted[j]=t;
            }
    printf("%-5s %-6s %-35s %-22s %-12s\n","Rank","ID","Title","Author","Search Count");
    print_line('-', 84);
    for(i=0;i<book_count;i++)
        printf("%-5d B%-5d %-35.35s %-22.22s %d\n",
            i+1, sorted[i].id, sorted[i].title, sorted[i].author, sorted[i].search_count);
}

/* ===== MEMBER FEATURES ===== */

void add_member() {
    print_header("ADD MEMBER");
    if(member_count >= MAX_MEMBERS) { printf("[!] Storage full.\n"); return; }
    Member m; memset(&m, 0, sizeof(m)); m.id = next_member_id(); get_today(m.join_date);
    printf("Name    : "); read_line(m.name,   MAX_STR); trim(m.name);
    printf("Phone   : "); read_line(m.phone,  MAX_STR); trim(m.phone);
    printf("Email   : "); read_line(m.email,  MAX_STR); trim(m.email);
    printf("Address : "); read_line(m.address,MAX_STR); trim(m.address);
    if(strlen(m.name)==0) { printf("[!] Name cannot be empty.\n"); return; }
    members[member_count++] = m; save_members();
    printf("\n[+] Member added! ID = M%03d | Joined: %s\n", m.id, m.join_date);
}

void view_members() {
    int i;
    print_header("MEMBER LIST");
    if(member_count == 0) { printf("  No members.\n"); return; }
    printf("%-6s %-22s %-14s %-28s %-7s %-10s\n",
        "ID","Name","Phone","Email","Active","Joined");
    print_line('-', 91);
    for(i=0;i<member_count;i++)
        printf("M%-5d %-22.22s %-14.14s %-28.28s %-7d %-10s\n",
            members[i].id,members[i].name,members[i].phone,
            members[i].email,members[i].active_issues,members[i].join_date);
    print_line('-', 91);
    printf("Total: %d member(s)\n", member_count);
}

void remove_member() {
    int i;
    print_header("REMOVE MEMBER");
    view_members(); if(member_count == 0) return;
    printf("\nEnter Member ID to remove: ");
    char tmp[16]; read_line(tmp,16); int id = atoi(tmp);
    for(i=0;i<issued_count;i++) {
        if(issued_list[i].member_id == id) {
            printf("[!] Cannot remove - has book '%s' still issued.\n",
                issued_list[i].book_title); return;
        }
    }
    for(i=0;i<member_count;i++) {
        if(members[i].id == id) {
            printf("Remove '%s'? (y/n): ", members[i].name);
            char c[4]; read_line(c,4);
            if(tolower(c[0]) != 'y') { printf("Cancelled.\n"); return; }
            int j; for(j=i;j<member_count-1;j++) members[j]=members[j+1];
            member_count--; save_members();
            printf("[+] Member removed.\n"); return;
        }
    }
    printf("[!] Member ID %d not found.\n", id);
}

void update_member() {
    char buf[MAX_STR];
    print_header("UPDATE MEMBER");
    view_members(); if(member_count == 0) return;
    printf("\nEnter Member ID to update: ");
    char tmp[16]; read_line(tmp,16); int id = atoi(tmp);
    Member *m = find_member(id);
    if(!m) { printf("[!] Member not found.\n"); return; }
    printf("-- Leave blank to keep current value --\n");
    printf("Name    [%s]: ", m->name);    read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(m->name,buf);
    printf("Phone   [%s]: ", m->phone);   read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(m->phone,buf);
    printf("Email   [%s]: ", m->email);   read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(m->email,buf);
    printf("Address [%s]: ", m->address); read_line(buf,MAX_STR); trim(buf); if(strlen(buf)) strcpy(m->address,buf);
    save_members();
    printf("[+] Member M%03d updated.\n", id);
}

void member_issue_history() {
    int i, found;
    print_header("MEMBER ISSUE HISTORY");
    view_members(); if(member_count == 0) return;
    printf("\nEnter Member ID: ");
    char tmp[16]; read_line(tmp,16); int mid = atoi(tmp);
    Member *m = find_member(mid);
    if(!m) { printf("[!] Member not found.\n"); return; }
    printf("\n  Member : %s (M%03d)\n", m->name, m->id);
    printf("  Phone  : %s | Email: %s\n", m->phone, m->email);
    printf("  Total books issued (all time): %d\n", m->total_issued);
    found = 0;
    printf("\n  -- Currently Issued --\n");
    printf("  %-5s %-32s %-12s %-12s\n","IsID","Book Title","Issue Date","Due Date");
    print_line('-', 65);
    for(i=0;i<issued_count;i++) {
        if(issued_list[i].member_id == mid) {
            printf("  #%-4d %-32.32s %-12s %-12s\n",
                issued_list[i].issue_id, issued_list[i].book_title,
                issued_list[i].issue_date, issued_list[i].due_date);
            found++;
        }
    }
    if(!found) printf("  (none)\n");
    found = 0;
    printf("\n  -- Return History --\n");
    printf("  %-5s %-32s %-12s %-12s %-5s %-4s\n",
        "HisID","Book Title","Issued","Returned","Days","Fine");
    print_line('-', 75);
    for(i=0;i<history_count;i++) {
        if(history[i].member_id == mid) {
            printf("  H%-4d %-32.32s %-12s %-12s %-5d %d\n",
                history[i].history_id, history[i].book_title,
                history[i].issue_date, history[i].return_date,
                history[i].days_kept,  history[i].fine_charged);
            found++;
        }
    }
    if(!found) printf("  (none)\n");
}

/* ===== ISSUE / RETURN ===== */

void issue_book() {
    int i; char tmp[16];
    print_header("ISSUE BOOK");
    view_members(); if(member_count == 0) return;
    printf("\nEnter Member ID: "); read_line(tmp,16); int mid = atoi(tmp);
    Member *mem = find_member(mid);
    if(!mem) { printf("[!] Member not found.\n"); return; }
    for(i=0;i<fine_count;i++) {
        if(fines[i].member_id == mid && !fines[i].paid) {
            printf("[!] Unpaid fine of %d tk for '%s'. Pay fine first.\n",
                fines[i].amount, fines[i].book_title); return;
        }
    }
    view_books(); if(book_count == 0) return;
    printf("\nEnter Book ID: "); read_line(tmp,16); int bid = atoi(tmp);
    Book *bk = find_book(bid);
    if(!bk)             { printf("[!] Book not found.\n"); return; }
    if(bk->quantity<=0) { printf("[!] No copies available.\n"); return; }
    for(i=0;i<issued_count;i++) {
        if(issued_list[i].book_id==bid && issued_list[i].member_id==mid) {
            printf("[!] Member already has this book.\n"); return;
        }
    }
    printf("Issue Date (DD-MM-YYYY) [today]: ");
    char date[MAX_STR]; read_line(date,MAX_STR);
    if(strlen(date)==0) get_today(date);
    printf("Borrow period in days [%d]: ", MAX_DAYS);
    char dstr[16]; read_line(dstr,16);
    int days = atoi(dstr); if(days <= 0) days = MAX_DAYS;
    char due[MAX_STR]; add_days_to_date(date, days, due);
    Issued rec; memset(&rec, 0, sizeof(rec));
    rec.issue_id=next_issue_id(); rec.book_id=bid;
    rec.member_id=mid; rec.days_allowed=days;
    strncpy(rec.book_title,  bk->title,  MAX_STR-1);
    strncpy(rec.member_name, mem->name,  MAX_STR-1);
    strncpy(rec.issue_date,  date,       MAX_STR-1);
    strncpy(rec.due_date,    due,        MAX_STR-1);
    issued_list[issued_count++] = rec;
    bk->quantity--; bk->total_issued++;
    mem->active_issues++; mem->total_issued++;
    save_issued(); save_books(); save_members();
    printf("\n[+] Issued! Issue ID = #%d | Due Date = %s\n", rec.issue_id, due);
}

void view_issued() {
    int i;
    print_header("CURRENTLY ISSUED BOOKS");
    if(issued_count == 0) { printf("  No books currently issued.\n"); return; }
    char today[MAX_STR]; get_today(today);
    printf("%-5s %-5s %-5s %-26s %-16s %-12s %-12s %s\n",
        "IsID","BkID","MbID","Book Title","Member","Issued","Due","Status");
    print_line('-', 100);
    for(i=0;i<issued_count;i++) {
        int diff = days_between(today, issued_list[i].due_date);
        char status[28];
        if(diff < 0) sprintf(status,"OVERDUE %d day(s)",-diff);
        else if(diff == 0) strcpy(status,"Due TODAY");
        else sprintf(status,"OK (%d days left)",diff);
        printf("#%-4d B%-4d M%-4d %-26.26s %-16.16s %-12s %-12s %s\n",
            issued_list[i].issue_id, issued_list[i].book_id,
            issued_list[i].member_id, issued_list[i].book_title,
            issued_list[i].member_name, issued_list[i].issue_date,
            issued_list[i].due_date, status);
    }
    print_line('-', 100);
    printf("Total: %d issued\n", issued_count);
}

void return_book() {
    int i;
    print_header("RETURN BOOK");
    view_issued(); if(issued_count == 0) return;
    printf("\nEnter Issue ID to return: ");
    char tmp[16]; read_line(tmp,16); int iid = atoi(tmp);
    for(i=0;i<issued_count;i++) {
        if(issued_list[i].issue_id == iid) {
            printf("Return date (DD-MM-YYYY) [today]: ");
            char ret_date[MAX_STR]; read_line(ret_date,MAX_STR);
            if(strlen(ret_date)==0) get_today(ret_date);
            int days_kept = days_between(issued_list[i].issue_date, ret_date);
            if(days_kept < 0) days_kept = 0;
            int overdue  = days_kept - issued_list[i].days_allowed;
            int fine_amt = overdue > 0 ? overdue * FINE_PER_DAY : 0;
            Book *bk = find_book(issued_list[i].book_id);
            if(bk) bk->quantity++;
            Member *mem = find_member(issued_list[i].member_id);
            if(mem && mem->active_issues > 0) mem->active_issues--;
            History h; memset(&h, 0, sizeof(h));
            h.history_id  = next_history_id();
            h.book_id     = issued_list[i].book_id;
            h.member_id   = issued_list[i].member_id;
            h.days_kept   = days_kept;
            h.fine_charged = fine_amt;
            strncpy(h.book_title,  issued_list[i].book_title,  MAX_STR-1);
            strncpy(h.member_name, issued_list[i].member_name, MAX_STR-1);
            strncpy(h.issue_date,  issued_list[i].issue_date,  MAX_STR-1);
            strncpy(h.return_date, ret_date,                   MAX_STR-1);
            history[history_count++] = h;
            if(fine_amt > 0) {
                Fine fn; memset(&fn, 0, sizeof(fn));
                fn.fine_id   = next_fine_id(); fn.member_id = issued_list[i].member_id;
                fn.book_id   = issued_list[i].book_id; fn.amount = fine_amt; fn.paid = 0;
                strncpy(fn.member_name, issued_list[i].member_name, MAX_STR-1);
                strncpy(fn.book_title,  issued_list[i].book_title,  MAX_STR-1);
                strncpy(fn.date,        ret_date,                   MAX_STR-1);
                fines[fine_count++] = fn;
                printf("\n  [!] OVERDUE by %d day(s). Fine: %d tk (Fine ID: F%d)\n",
                    overdue, fine_amt, fn.fine_id);
                save_fines();
            }
            printf("[+] Returned: '%s' from '%s'\n",
                issued_list[i].book_title, issued_list[i].member_name);
            printf("    Days kept: %d | Fine: %d tk\n", days_kept, fine_amt);
            int j; for(j=i;j<issued_count-1;j++) issued_list[j]=issued_list[j+1];
            issued_count--;
            save_issued(); save_books(); save_members(); save_history();
            return;
        }
    }
    printf("[!] Issue ID %d not found.\n", iid);
}

/* ===== OVERDUE REPORT ===== */
void overdue_report() {
    int i, found = 0, total_fine = 0;
    print_header("OVERDUE BOOKS REPORT");
    char today[MAX_STR]; get_today(today);
    printf("%-5s %-28s %-18s %-12s %-8s %s\n",
        "IsID","Book","Member","Due Date","Overdue","Fine(tk)");
    print_line('-', 84);
    for(i=0;i<issued_count;i++) {
        int diff = days_between(today, issued_list[i].due_date);
        if(diff < 0) {
            int od = -diff, fine = od * FINE_PER_DAY;
            total_fine += fine;
            printf("#%-4d %-28.28s %-18.18s %-12s %-8d %d\n",
                issued_list[i].issue_id, issued_list[i].book_title,
                issued_list[i].member_name, issued_list[i].due_date, od, fine);
            found++;
        }
    }
    if(!found) printf("  No overdue books. All good!\n");
    else { print_line('-', 84); printf("  Total overdue: %d | Est. fines: %d tk\n", found, total_fine); }
}

/* ===== RETURN HISTORY ===== */
void view_history() {
    int i;
    print_header("RETURN HISTORY");
    if(history_count == 0) { printf("  No return history.\n"); return; }
    printf("%-6s %-28s %-18s %-12s %-12s %-5s %s\n",
        "HisID","Book Title","Member","Issued","Returned","Days","Fine(tk)");
    print_line('-', 92);
    for(i=history_count-1;i>=0;i--)
        printf("H%-5d %-28.28s %-18.18s %-12s %-12s %-5d %d\n",
            history[i].history_id, history[i].book_title,
            history[i].member_name, history[i].issue_date,
            history[i].return_date, history[i].days_kept,
            history[i].fine_charged);
    print_line('-', 92);
    printf("Total records: %d\n", history_count);
}

/* ===== FINE MANAGEMENT ===== */
void view_fines() {
    int i, total_unpaid = 0;
    print_header("FINES");
    if(fine_count == 0) { printf("  No fines recorded.\n"); return; }
    printf("%-6s %-18s %-28s %-8s %-8s %-12s\n",
        "FineID","Member","Book","Amount","Status","Date");
    print_line('-', 85);
    for(i=0;i<fine_count;i++) {
        printf("F%-5d %-18.18s %-28.28s %-8d %-8s %-12s\n",
            fines[i].fine_id, fines[i].member_name, fines[i].book_title,
            fines[i].amount, fines[i].paid ? "PAID" : "UNPAID", fines[i].date);
        if(!fines[i].paid) total_unpaid += fines[i].amount;
    }
    print_line('-', 85);
    printf("Total unpaid: %d tk\n", total_unpaid);
}

void pay_fine() {
    int i;
    print_header("PAY FINE");
    view_fines(); if(fine_count == 0) return;
    printf("\nEnter Fine ID to mark as paid: ");
    char tmp[16]; read_line(tmp,16); int fid = atoi(tmp);
    for(i=0;i<fine_count;i++) {
        if(fines[i].fine_id == fid) {
            if(fines[i].paid) { printf("[!] Fine already paid.\n"); return; }
            fines[i].paid = 1; save_fines();
            printf("[+] Fine F%d (%d tk) marked PAID for '%s'.\n",
                fid, fines[i].amount, fines[i].member_name);
            return;
        }
    }
    printf("[!] Fine ID %d not found.\n", fid);
}

/* ===== STATISTICS ===== */
void statistics() {
    int i, total_qty=0, available_books=0;
    int unpaid_fines=0, total_fine_amt=0;
    int max_issued=0, max_search=0;
    char pop_book[MAX_STR]="N/A", top_search[MAX_STR]="N/A";
    print_header("LIBRARY STATISTICS DASHBOARD");
    for(i=0;i<book_count;i++) {
        total_qty += books[i].quantity;
        if(books[i].quantity > 0) available_books++;
        if(books[i].total_issued > max_issued) { max_issued=books[i].total_issued; strncpy(pop_book,books[i].title,MAX_STR-1); }
        if(books[i].search_count > max_search) { max_search=books[i].search_count; strncpy(top_search,books[i].title,MAX_STR-1); }
    }
    for(i=0;i<fine_count;i++) {
        total_fine_amt += fines[i].amount;
        if(!fines[i].paid) unpaid_fines += fines[i].amount;
    }
    char today[MAX_STR]; get_today(today);
    int overdue_count = 0;
    for(i=0;i<issued_count;i++)
        if(days_between(today, issued_list[i].due_date) < 0) overdue_count++;
    printf("\n");
    printf("  BOOKS\n"); print_line('-', 45);
    printf("  Total unique titles    : %d\n", book_count);
    printf("  Total copies in library: %d\n", total_qty);
    printf("  Titles available now   : %d\n", available_books);
    printf("  Currently issued       : %d\n", issued_count);
    printf("  Overdue right now      : %d\n", overdue_count);
    printf("  Total returns (ever)   : %d\n", history_count);
    printf("\n  MEMBERS\n"); print_line('-', 45);
    printf("  Total registered       : %d\n", member_count);
    printf("\n  POPULAR BOOKS\n"); print_line('-', 45);
    printf("  Most issued  : %.38s (%d times)\n", pop_book,   max_issued);
    printf("  Most searched: %.38s (%d times)\n", top_search, max_search);
    printf("\n  FINES\n"); print_line('-', 45);
    printf("  Total fines (ever)     : %d tk\n", total_fine_amt);
    printf("  Unpaid fines           : %d tk\n", unpaid_fines);
    printf("\n  CONFIG: Fine = %d tk/day | Borrow period = %d days\n", FINE_PER_DAY, MAX_DAYS);
}

/* ===== MAIN MENU ===== */
void print_menu() {
    printf("\n"); print_line('=', 52);
    printf("       LIBRARY MANAGEMENT SYSTEM v2.0\n");
    print_line('=', 52);
    printf("  -- BOOKS --\n");
    printf("   1.  Add Book         2. View Books\n");
    printf("   3.  Search Book      4. Update Book\n");
    printf("   5.  Delete Book      6. Check Availability\n");
    printf("   7.  Search Count Report\n");
    printf("  -- MEMBERS --\n");
    printf("   8.  Add Member       9. View Members\n");
    printf("  10.  Update Member   11. Remove Member\n");
    printf("  12.  Member History\n");
    printf("  -- ISSUE / RETURN --\n");
    printf("  13.  Issue Book      14. View Issued\n");
    printf("  15.  Return Book     16. Overdue Report\n");
    printf("  -- HISTORY & FINES --\n");
    printf("  17.  Return History  18. View Fines\n");
    printf("  19.  Pay Fine\n");
    printf("  -- REPORTS --\n");
    printf("  20.  Statistics Dashboard\n");
    print_line('-', 52);
    printf("   0.  Exit\n");
    print_line('=', 52);
    printf("  Choice: ");
}

int main() {
    load_books(); load_members(); load_issued();
    load_history(); load_fines();
    printf("\n"); print_line('*', 52);
    printf("  Welcome to Library Management System v2.0\n");
    printf("  CSV Files: books | members | issued\n");
    printf("             history | fines\n");
    printf("  Fine: %d tk/day | Borrow period: %d days\n", FINE_PER_DAY, MAX_DAYS);
    print_line('*', 52);
    char input[16]; int choice;
    while(1) {
        print_menu(); read_line(input,16); choice = atoi(input);
        switch(choice) {
            case  1: add_book();             break;
            case  2: view_books();           break;
            case  3: search_book();          break;
            case  4: update_book();          break;
            case  5: delete_book();          break;
            case  6: check_availability();   break;
            case  7: search_count_report();  break;
            case  8: add_member();           break;
            case  9: view_members();         break;
            case 10: update_member();        break;
            case 11: remove_member();        break;
            case 12: member_issue_history(); break;
            case 13: issue_book();           break;
            case 14: view_issued();          break;
            case 15: return_book();          break;
            case 16: overdue_report();       break;
            case 17: view_history();         break;
            case 18: view_fines();           break;
            case 19: pay_fine();             break;
            case 20: statistics();           break;
            case  0: printf("\n  All data saved. Goodbye!\n\n"); return 0;
            default: printf("[!] Invalid option. Enter 0-20.\n");
        }
    }
    return 0;
}
