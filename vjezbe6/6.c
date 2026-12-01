/*
Napisati program koji čita datoteku racuni.txt u kojoj su zapisani nazivi svih datoteka koji
predstavljaju pojedini račun. Na početku svake datoteke je zapisan datum u kojem vremenu je
račun izdat u formatu YYYY-MM-DD. Svaki sljedeći red u datoteci predstavlja artikl u formatu
naziv, količina, cijena. Potrebno je formirati vezanu listu računa sortiranu po datumu. Svaki čvor
vezane liste sadržava vezanu listu artikala sortiranu po nazivu artikla. Nakon toga potrebno je
omogućiti upit kojim će korisnik saznati koliko je novaca sveukupno potrošeno na specifični
artikl u određenom vremenskom razdoblju i u kojoj je količini isti kupljen.
*/

// interpretirat ću da je cijena pored artikla već pomnožena s bazičnom cijenom
// toliko puta koliko je artikl kupljen

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define _CRT_SECURE_NO_WARNINGS
#define ALLOC_FAILED_MSG "Alociranje memorije nije uspjelo"
#define ALLOC_FAILED_CODE -1
#define FOPEN_FAILED_MSG "Otvaranje datoteke nije uspjelo"
#define FOPEN_FAILED_CODE -2
#define PARSE_FAILED_MSG "Prilozena datoteka sadrzi neispravan sadrzaj, provjerite sintaksu"
#define PARSE_FAILED_CODE -3
#define STRING_MAX 512
#define SIZE_NAME 25 // 24 znakova za sam naziv + '\0'
#define SIZE_DATE 11 // 10 znakova za format + '\0'
#define DEBUG 1

typedef struct _Article* PositionArt;
typedef struct _Article {
    char name[SIZE_NAME];
    int quantity;
    float price;
    PositionArt next;
} Article;
typedef struct _Receipt* PositionRec;
typedef struct _Receipt {
    char date[SIZE_DATE];
    PositionRec next;
    PositionArt headArt;
} Receipt;

// nisam nazvao insert jer funkcionira drukčije
// tj. već prima pointer
int placeSortedRec(char*, PositionRec, PositionRec);
int placeSortedArt(char*, PositionArt, PositionArt);
int freeAll(PositionRec);
int processReceipt(char*, PositionRec);
int calculateStats(char*, char*, char*, float*, int*, PositionRec);
int checkDateValidity(char*);

int main()
{
    int status, totalQuantity, returnCode = 0;
    float totalExpenses;
    char buf1[STRING_MAX], buf2[STRING_MAX], buf3[STRING_MAX];
    FILE* fp;

    Receipt headRec = { 0 };

    fp = fopen("racuni.txt", "r");
    if (fp == NULL)
    {
        perror(FOPEN_FAILED_MSG);
        return FOPEN_FAILED_CODE;
    }

    // prolazimo kroz sve račune, podržava whitespace
    // ovdje počinje dinamička alokacija
    while (fgets(buf1, sizeof(buf1), fp))
    {
        // ovo briše newline iz fgets outputa
        buf1[strcspn(buf1, "\n")] = '\0';
        status = processReceipt(buf1, &headRec);
        if (status)
        {
            returnCode = status;
            break;
        }
    }

    while (1)
    {
        printf("Upisite ime artikla (ili \"END\" za izlaz): ");
        scanf("%s", buf1);
        if (strcmp("END", buf1) == 0) break;

        printf("Upisite pocetni datum (YYYY-MM-DD): ");
        scanf("%s", buf2);
        if (checkDateValidity(buf2))
        {
            fputs("Netocno upisan datum 1\n", stderr);
            returnCode = PARSE_FAILED_CODE;
            break;
        }

        printf("Upisite zavrsni datum (YYYY-MM-DD): ");
        scanf("%s", buf3);
        if (checkDateValidity(buf3))
        {
            fputs("Netocno upisan datum 2\n", stderr);
            returnCode = PARSE_FAILED_CODE;
            break;
        }

        printf("Racunam...\n");
        calculateStats(buf1, buf2, buf3, &totalExpenses, &totalQuantity, &headRec);
        if (totalExpenses == 0)
            printf("Artikl ne postoji u odabranom rasponu\n");
        else
        {
            printf("Ukupno potroseno novca: %f\n", totalExpenses);
            printf("Ukupno kolicina: %d\n", totalQuantity);
        }
    }

    freeAll(&headRec);
    fclose(fp);

    return returnCode;
}

int processReceipt(char* filename, PositionRec head)
{
    int quantity;
    float price;
    char buf[STRING_MAX];
    PositionRec newRec;
    PositionArt newArt;
    FILE* fp;
    
    fp = fopen(filename, "r");
    if (fp == NULL)
    {
        perror(FOPEN_FAILED_MSG);
        return FOPEN_FAILED_CODE;
    }

    // date
    if (fscanf(fp, "%s", buf) != 1)
    {
        fputs(PARSE_FAILED_MSG, stderr);
        return PARSE_FAILED_CODE;
    }
    if (checkDateValidity(buf))
    {
        fputs(PARSE_FAILED_MSG, stderr);
        return PARSE_FAILED_CODE;
    }

    // stvaramo Article head
    newArt = (PositionArt)malloc(sizeof(Article));
    if (newArt == NULL)
    {
        perror(ALLOC_FAILED_MSG);
        return ALLOC_FAILED_CODE;
    }
    newArt->name[0] = '\0';
    newArt->next = NULL;
    newArt->price = 0;
    newArt->quantity = 0;

    newRec = (PositionRec)malloc(sizeof(Receipt));
    if (newRec == NULL)
    {
        perror(ALLOC_FAILED_MSG);
        return ALLOC_FAILED_CODE;
    }
    strcpy(newRec->date, buf);
    newRec->next = NULL;
    newRec->headArt = newArt;
    placeSortedRec(buf, newRec, head);

    while (fscanf(fp, "%s %d %f", buf, &quantity, &price) == 3)
    {
        if (strlen(buf) > SIZE_NAME - 1)
        {
            fprintf(stderr, PARSE_FAILED_MSG);
            return PARSE_FAILED_CODE;
        }
        newArt = (PositionArt)malloc(sizeof(Article));
        if (newArt == NULL)
        {
            perror(ALLOC_FAILED_MSG);
            return ALLOC_FAILED_CODE;
        }
        strcpy(newArt->name, buf);
        newArt->quantity = quantity;
        newArt->price = price;
        newArt->next = NULL;
        placeSortedArt(buf, newArt, newRec->headArt);
    }

    return 0;
}

int placeSortedRec(char* date, PositionRec rec, PositionRec p)
{
    while (p->next != NULL)
    {
        if (strcmp(p->next->date, date) > 0)
        {
            rec->next = p->next;
            p->next = rec;
            break;
        }
        p = p->next;
    }
    // došli smo do kraja, moramo dodati
    if (p->next == NULL) p->next = rec;
    return 0;
}

int placeSortedArt(char* name, PositionArt art, PositionArt p)
{
    while (p->next != NULL)
    {
        if (strcmp(p->next->name, name) > 0)
        {
            art->next = p->next;
            p->next = art;
            break;
        }
        p = p->next;
    }
    // došli smo do kraja, moramo dodati
    if (p->next == NULL) p->next = art;
    return 0;
}

int calculateStats(char* productName, char* startingDate, char* endingDate,
    float* totalExpenses, int* totalQuantity, PositionRec p)
{
    PositionArt pa;

    *totalExpenses = 0;
    *totalQuantity = 0;

    p = p->next;

    while (p != NULL)
    {
        pa = p->headArt->next;

        #if DEBUG
        printf("> Usporedujem p->date i startingDate: %d %d\n",
            strcmp(p->date, startingDate), strcmp(p->date, startingDate) > 0);
        printf("> Usporedujem p->date i endingDate: %d %d\n",
            strcmp(p->date, endingDate), strcmp(p->date, endingDate) < 0);
        #endif

        if (strcmp(p->date, startingDate) > 0 && strcmp(p->date, endingDate) < 0)
        {
            while (pa != NULL)
            {
                if (strcmp(pa->name, productName) == 0)
                {
                    *totalExpenses += pa->price;
                    *totalQuantity += pa->quantity;
                }
                pa = pa->next;
            }
        }
        else if (strcmp(p->date, endingDate) > 0)
            break;

        p = p->next;
    }

    return 0;
}

int checkDateValidity(char* toInspect)
{
    int i;
    if (toInspect[4] != '-' || toInspect[7] != '-' || toInspect[SIZE_DATE - 1] != '\0')
        return -1;
    for (i = 0; i < SIZE_DATE - 1; i++)
    {
        if (i == 4 || i == 7) continue;
        if (toInspect[i] < '0' || toInspect[i] > '9')
            return -1;
    }
    return 0;
}

int freeAll(PositionRec p)
{
    PositionRec nextRec, head = p;
    PositionArt nextArt, pa;

    p = p->next; // ne možemo brisati rec head
    
    while (p != NULL)
    {
        pa = p->headArt;
        while (pa != NULL)
        {
            nextArt = pa->next;
            free(pa);
            pa = nextArt;
        }
        nextRec = p->next;
        free(p);
        p = nextRec;
    }

    head->next = NULL;

    return 0;
}
