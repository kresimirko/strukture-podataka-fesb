/* 7. Napisati program koji pomoću vezanih listi (stabala) predstavlja strukturu direktorija.
Omogućiti unos novih direktorija i pod-direktorija, ispis sadržaja direktorija i
povratak u prethodni direktorij. Točnije program treba preko menija simulirati
korištenje DOS naredbi: 1-"md", 2 -"cd dir", 3 -"cd..", 4 -"dir" i 5 – izlaz. */

// !! Ovo sadrži neuredan kod !!

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define _CRT_SECURE_NO_WARNINGS
#define ALLOC_FAILED_MSG "Alociranje memorije nije uspjelo"
#define ALLOC_FAILED_CODE -1
#define DIR_NOT_FOUND_MSG "Ne postoji direktorij"
#define DIR_NOT_FOUND_CODE -2
#define DIR_EXISTS_MSG "Vec postoji direktorij"
#define DIR_EXISTS_CODE -3
#define CMD_NOT_FOUND_MSG "Ne postoji naredba"
#define CMD_NOT_FOUND_CODE -4
#define STRING_MAX 2048
#define DEBUG
#define INTRO_MSG "Za pomoc upisite \"help\""
#define HELP_MSG "Moguce komande:\n\
dir:   bez argumenata prikazuje sve poddirektorije trenutnog, s argumentima prikazuje poddirektorije svakog direktorija koji je argument\n\
tree:  isto kao dir, ali pokazuje i poddirektorije poddirektorija rekurzivno u obliku stabla\n\
mkdir: stvara jedan ili vise direktorija kao poddirektorije trenutnog\n\
rmdir: brise jedan ili vise poddirektorija trenutnog i sve njihove poddirektorije\n\
cd:    prebacuje se u poddirektorij trenutnog osim ako je arguemnt \"..\" u kojem slucaju se ide u naddirektorij. Ignorira ostale argumente\n\
exit:  brisanje svih mapa i izlaz iz programa"

typedef struct _Directory* DirPos;
typedef struct _Directory {
    char name[STRING_MAX];
    DirPos next;
    DirPos subDirHead;
} Directory;
typedef struct _Stack* StackPos;
typedef struct _Stack {
    DirPos dirOfLevel;
    StackPos next;
} Stack;

int insertDirSorted(char*, DirPos);
int printSubdirs(DirPos);
int printTree(DirPos, int);
DirPos findDir(char*, StackPos, int);
int enterDir(char*, StackPos, char*, char*);
int removeDir(char*, StackPos);
int removeAllDirsRec(DirPos);
int push(DirPos, StackPos);
int pop(StackPos);

int main()
{
    int status = 0;
    char command[STRING_MAX];
    char workingDirPath[STRING_MAX];
    char* token;

    // bolje nazvati root nego head
    // jer zapravo sadrži informaciju i nije samo dummy
    Directory dirRoot = { 0 };
    // za stack može head
    Stack stackHead = { 0 };

    dirRoot.subDirHead = (DirPos)malloc(sizeof(Directory));
    if (dirRoot.subDirHead == NULL)
    {
        perror(ALLOC_FAILED_MSG);
        return ALLOC_FAILED_CODE;
    }
    dirRoot.subDirHead->name[0] = '\0';
    dirRoot.subDirHead->next = NULL;
    dirRoot.subDirHead->subDirHead = NULL;

    stackHead.next = (StackPos)malloc(sizeof(Stack));
    if (stackHead.next == NULL)
    {
        free(dirRoot.subDirHead);
        perror(ALLOC_FAILED_MSG);
        return ALLOC_FAILED_CODE;
    }
    stackHead.next->dirOfLevel = &dirRoot; // jako janky, ali eto

    puts(INTRO_MSG);
    strcpy(workingDirPath, "/");

    while (status != ALLOC_FAILED_CODE)
    {
        printf("%s > ", workingDirPath); // printanje prompta
        // učitavanje naredbe
        fgets(command, sizeof(command), stdin);
        // zamjenjuje \n na kraju stringa s \0
        command[strcspn(command, "\n")] = '\0';
        // uzimamo prvi argument
        token = strtok(command, " ");
        // jao da barem ovdje mogu switch case
        if (!token)
            continue;
        else if (strcmp(token, "exit") == 0)
            break;
        else if (strcmp(token, "help") == 0)
            puts(HELP_MSG);
        else if (strcmp(token, "md") == 0 || strcmp(token, "mkdir") == 0)
        {
            token = strtok(NULL, " "); // idemo na sljedeći argument
            if (!token) puts("mkdir: fali argument");
            while (token)
            {
                status = insertDirSorted(token, stackHead.next->dirOfLevel->subDirHead);
                if (status && status != DIR_EXISTS_CODE) break;
                token = strtok(NULL, " ");
            }
        }
        else if (strcmp(token, "rm") == 0 || strcmp(token, "rmdir") == 0)
        {
            token = strtok(NULL, " "); // idemo na sljedeći argument
            if (!token) puts("rmdir: fali argument");
            while (token)
            {
                status = removeDir(token, &stackHead);
                if (status && status != DIR_NOT_FOUND_CODE) break;
                token = strtok(NULL, " ");
            }
        }
        else if (strcmp(token, "dir") == 0 || strcmp(token, "ls") == 0
                || strcmp(token, "tree") == 0)
        {
            // meni je žao na ovako lošem kodu :(
            int isTree = 0;
            if (strcmp(token, "tree") == 0) isTree = 1;
            token = strtok(NULL, " ");
            if (!token)
                status = isTree ?
                    printTree(stackHead.next->dirOfLevel->subDirHead, 0) :
                    printSubdirs(stackHead.next->dirOfLevel);
            else while (token) // else { while () {} }
            {
                status = enterDir(token, &stackHead, NULL, isTree ? "tree" : "dir");
                if (status && status != DIR_NOT_FOUND_CODE) break;
                if (status == DIR_NOT_FOUND_CODE)
                {
                    token = strtok(NULL, " ");
                    continue;
                }
                status = isTree ?
                    printTree(stackHead.next->dirOfLevel->subDirHead, 0) :
                    printSubdirs(stackHead.next->dirOfLevel);
                if (status) return status;
                status = pop(&stackHead);
                if (status) return status;
                token = strtok(NULL, " ");
            }
        }
        else if (strcmp(token, "cd") == 0)
        {
            token = strtok(NULL, " ");
            // sam pop() provjeri ima li elemenata tako da je ovo ok
            if (strcmp(token, "..") == 0)
            {
                status = pop(&stackHead);
                if (status && status != DIR_NOT_FOUND_CODE) break;
                // ovdje zamjenjujemo zadnji slash s \0 da "odlomimo" zadnji dio
                if (stackHead.next->dirOfLevel->name[0] != '\0')
                    strrchr(workingDirPath, '/')[0] = '\0';
                else
                    strcpy(workingDirPath, "/");
            }
            else
            {
                status = enterDir(token, &stackHead, workingDirPath, "cd");
                if (status && status != DIR_NOT_FOUND_CODE) break;
            }
        }
        else
            fprintf(stderr, "shell: %s \"%s\"\n", CMD_NOT_FOUND_MSG, token); // ignorirajmo return
    }

    // cleanup
    removeAllDirsRec(dirRoot.subDirHead);
    while (stackHead.next->dirOfLevel->name[0] != '\0')
        pop(&stackHead);
    free(stackHead.next);

    return status;
}

int push(DirPos dp, StackPos p)
{
    StackPos newP = (StackPos)malloc(sizeof(Stack));
    if (newP == NULL)
    {
        perror(ALLOC_FAILED_MSG);
        return ALLOC_FAILED_CODE;
    }
    newP->dirOfLevel = dp;
    newP->next = p->next;
    p->next = newP;
    return 0;
}

int pop(StackPos p)
{
    StackPos temp;
    // ako nismo u root diru...
    if (p->next->dirOfLevel->name[0] != '\0')
    {
        temp = p->next->next;
        free(p->next);
        p->next = temp;
    }
    return 0;
}

DirPos findDir(char* dirName, StackPos p, int findPrev)
{
    // ovaj stack uvijek ima barem jedan element (root dir)
    DirPos dpp = p->next->dirOfLevel->subDirHead;

    while (dpp->next != NULL)
    {
        if (strcmp(dpp->next->name, dirName) == 0)
            break;
        else if (strcmp(dpp->next->name, dirName) > 0)
            return NULL;
        dpp = dpp->next;
    }
    // malo je ovo smotano, ali:
    // ako tražimo trenutačni: vrati trenutačni
    //                         ako ga nismo našli, svejedno se vraća NULL
    // ako tražimo prethodni:  vrati prethodni jedino ako sljedeći nije NULL
    //                         jer u tom slučaju nismo ni našli prethodni
    //                         (moguće je da se vrati head)
    return findPrev ? (dpp->next ? dpp : NULL) : dpp->next;
}

int enterDir(char* dirName, StackPos p, char* path, char* origCom)
{
    int status = 0;

    DirPos found = findDir(dirName, p, 0);
    if (found == NULL)
    {
        fprintf(stderr, "%s: %s \"%s\"\n", origCom, DIR_NOT_FOUND_MSG, dirName);
        return DIR_NOT_FOUND_CODE;
    }

    status = push(found, p); // može vratiti alloc error
    if (status) return status;

    if (path != NULL)
    {
        if (strcmp(path, "/") != 0)
            strcat(path, "/");
        strcat(path, dirName);
    }

    return status;
}

int removeDir(char* dirName, StackPos p)
{
    DirPos temp;

    DirPos foundPrev = findDir(dirName, p, 1);
    if (foundPrev == NULL)
    {
        fprintf(stderr, "rmdir: %s \"%s\"\n", DIR_NOT_FOUND_MSG, dirName);
        return DIR_NOT_FOUND_CODE;
    }

    removeAllDirsRec(foundPrev->next->subDirHead);
    temp = foundPrev->next->next; // znamo da postoji
    free(foundPrev->next);
    foundPrev->next = temp;

    return 0;
}

int removeAllDirsRec(DirPos dp)
{
    // ovo briše i head
    DirPos temp;
    while (dp != NULL)
    {
        if (dp->subDirHead != NULL)
        {
            removeAllDirsRec(dp->subDirHead);
            dp->subDirHead = NULL; // nepotrebno, ali eto
        }

        temp = dp->next;
        free(dp);
        dp = temp;
    }
    return 0;
}

int insertDirSorted(char* dirName, DirPos dp)
{
    DirPos newD = (DirPos)malloc(sizeof(Directory));
    if (newD == NULL)
    {
        perror(ALLOC_FAILED_MSG);
        return ALLOC_FAILED_CODE;
    }
    DirPos newDSub = (DirPos)malloc(sizeof(Directory));
    if (newDSub == NULL)
    {
        free(newD);
        perror(ALLOC_FAILED_MSG);
        return ALLOC_FAILED_CODE;
    }
    //puts(dirName);
    strcpy(newD->name, dirName);
    newDSub->name[0] = '\0';
    newDSub->next = NULL;
    newDSub->subDirHead = NULL;
    newD->subDirHead = newDSub;

    while (dp->next != NULL)
    {
        if (strcmp(dirName, dp->next->name) == 0)
        {
            fprintf(stderr, "mkdir: %s \"%s\"\n", DIR_EXISTS_MSG, dirName);
            return DIR_EXISTS_CODE;
        }
        if (strcmp(dirName, dp->next->name) < 0) break;
        dp = dp->next;
    }
    newD->next = dp->next;
    dp->next = newD;

    return 0;
}

int printSubdirs(DirPos dp)
{
    if (dp->subDirHead->next == NULL)
    {
        // printf("dir: Direktorij \"%s\" je prazan\n", dp->name);
        return 0;
    }
    dp = dp->subDirHead->next;

    while (dp->next != NULL) // sve osim zadnjeg
    {
        printf("%s\t", dp->name);
        dp = dp->next;
    }
    printf("%s\n", dp->name); // zadnji ispisujemo bez tab

    return 0;
}

int printTree(DirPos dp, int level)
{
    int i;
    if (level == 0) puts(".");

    dp = dp->next;
    while (dp != NULL)
    {
        for (i = 0; i < level; i++)
            printf("  ");
        printf("L %s\n", dp->name);

        if (dp->subDirHead != NULL)
            printTree(dp->subDirHead, level + 1);

        dp = dp->next;
    }

    return 0;
}
