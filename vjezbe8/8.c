/* 8. Napisati program koji omogućava rad s binarnim stablom pretraživanja. Treba
omogućiti unošenje novog elementa u stablo, ispis elemenata (inorder, preorder, postorder i
level order), brisanje i pronalaženje nekog elementa. */

// napravljeno prema dijagramima u PDF-u predavanja

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define _CRT_SECURE_NO_WARNINGS
#define ALLOC_FAILED_MSG "Alociranje memorije nije uspjelo"
#define ALLOC_FAILED_CODE -1
#define INTRO_MSG "Upisite:\n\
0   - za izlaz\n\
101 - za dodavanje upisanog elementa\n\
201 - za brisanje upisanog elementa\n\
202 - za brisanje sve djece upisanog elementa\n\
203 - za brisanje svih elemenata (osim roota)\n\
301 - za pronalazenje upisanog elementa\n\
302 - za pronalazenje najmanjeg el.\n\
303 - za pronalazenje najveceg el.\n\
401 - za ispisivanje u inorder obliku\n\
402 - za ispisivanje u preorder obliku\n\
403 - za ispisivanje u postorder obliku\n\
404 - za ispisivanje u level order obliku\n\
500 - za ponovni prikaz ove poruke\n\
Za mijenjanje roota izbrisite sve pa ce Vas program pitati za novi root.\n\
Vec je upisano 10 nasumicnih elemenata s vrijednostima od 1 do 20.\n\
Ako ih zelite izbrisati, koristite 203."

typedef struct _NumStack* PosStack;
// zbog toga što je stog moramo proći kroz stablo s desna na lijevo
typedef struct _NumStack {
    int el;
    PosStack next;
} NumStack;

typedef struct _LevelMap* PosMap;
typedef struct _LevelMap { // nije baš nekakav map, ali eto
    // broj razine ne treba jer brojanjem možemo znati razinu
    PosStack levelStackHead;
    PosMap next;
} LevelMap;

typedef struct _Tree* Position;
typedef struct _Tree {
    int el;
    Position l;
    Position r;
} Tree;

Position insert(int, Position, int*, Position*);
int insertRand(Position);
Position erase(int, Position);
int eraseAllFrom(Position);
Position findMin(Position);
Position findMax(Position);
Position findSpec(int, Position);
int printInorder(Position, int);
int printPreorder(Position, int);
int printPostorder(Position, int);
int printLevelOrder(Position);
int printLevelOrderPrepStacks(Position, PosMap, int);

int main()
{
    int i = 1, j, status = 0;
    Position temp = NULL;
    Tree head = { 0 };

    printf("Unesite root element stabla: ");
    scanf("%d", &head.el);

    srand(time(NULL));
    status = insertRand(&head);

    puts(INTRO_MSG);
    while (i && !status)
    {
        printf("> ");
        scanf("%d", &i);
        switch (i) // printf ovdje jedino koristim za upozorenja i upite
        {
            case 0: // izlaz
                break;
            case 101: // dodavanje jednog
                printf("Unesite element: ");
                scanf("%d", &j);
                temp = NULL;
                insert(j, &head, &status, &temp);
                if (temp == NULL)
                    puts("Element nije dodan; moguci duplikat");
                break;
            case 201: // brisanje jednog
                printf("Unesite element: ");
                scanf("%d", &j);
                // ovo je malo smotano...
                // ako head ima dva djeteta onda će algoritam raditi kako treba i nikad neće doći do free()
                if (j == head.el && (head.l == NULL || head.r == NULL))
                {
                    if (head.l == NULL && head.r == NULL)
                    {
                        printf("Novi root element: ");
                        scanf("%d", &head.el);
                        break;
                    }
                    // ako nema dva djeteta onda moramo ovako brisati:
                    if (head.l != NULL)
                    {
                        head.el = head.l->el;
                        temp = head.l;
                        head.l = head.l->l;
                        head.r = head.l->r;
                        free(temp);
                    }
                    else if (head.r != NULL)
                    {
                        head.el = head.r->el;
                        temp = head.r;
                        head.l = head.r->l;
                        head.r = head.r->r;
                        free(temp);
                    }
                }
                else
                    erase(j, &head);
                break;
            case 202: // brisanje djece
                printf("Unesite element: ");
                scanf("%d", &j);
                temp = findSpec(j, &head);
                if (temp == NULL)
                    printf("Element \"%d\" ne postoji", j);
                else
                    eraseAllFrom(temp);
                break;
            case 203: // brisanje svih u stablu
                eraseAllFrom(&head);
                break;
            case 301: // pronalaženje jednog
                printf("Unesite element: ");
                scanf("%d", &j);
                temp = findSpec(j, &head);
                printf("Element \"%d\" ", j);
                if (temp != NULL)
                    // ignorirajte compiler upozorenje za pointer u int cast
                    printf("je na adresi \"0x%X\"\n", temp);
                else
                    printf("ne postoji\n");
                break;
            case 302: // pronalaženje najmanjeg
                temp = findMin(&head);
                if (temp != NULL) // da bude NULL se ne bi trebalo nikad dogoditi...
                    printf("Najmanji element je \"%d\" na adresi \"0x%X\"\n", temp->el, temp);
                break;
            case 303: // pronalaženje najvećeg
                temp = findMax(&head);
                if (temp != NULL)
                    printf("Najveci element je \"%d\" na adresi \"0x%X\"\n", temp->el, temp);
                break;
            case 401: // inorder
                printInorder(&head, 0);
                putchar('\n');
                break;
            case 402: // preorder
                printPreorder(&head, 0);
                break;
            case 403: // postorder
                printPostorder(&head, 0);
                break;
            case 404: // level order
                status = printLevelOrder(&head);
                break;
            case 500: // ponovni prikaz poruke
                puts(INTRO_MSG);
                break;
        }
    }

    if (status == ALLOC_FAILED_CODE)
        perror(ALLOC_FAILED_MSG);

    eraseAllFrom(&head);

    return 0;
}

Position insert(int el, Position p, int* status, Position* added)
{
    if (p == NULL)
    {
        p = (Position)malloc(sizeof(Tree));
        if (p == NULL)
        {
            *status = ALLOC_FAILED_CODE;
            return NULL;
        }
        *added = p;
        p->el = el;
        p->l = NULL;
        p->r = NULL;
    }
    else if (el < p->el)
        p->l = insert(el, p->l, status, added);  
    else if (el > p->el)
        p->r = insert(el, p->r, status, added);
    return p;
}

int insertRand(Position head)
{
    int i, r, status = 0;
    Position temp;
    for (i = 0; i < 10; i++)
    {
        temp = NULL;
        r = rand() % 20 + 1;

        insert(r, head, &status, &temp);
        if (status == ALLOC_FAILED_CODE)
            return status;

        // ponovno, ne želimo duplikate. ako nas svemir mrzi, vrtit će se zauvijek
        if (temp == NULL)
            i--;
    }
    return status;
}

Position erase(int el, Position p)
{
    Position temp;
    if (p == NULL)
        printf("Nema el. \"%d\" pa se ne moze izbrisati", el);
    else if (el < p->el)
        p->l = erase(el, p->l);
    else if (el > p->el)
        p->r = erase(el, p->r);
    else if (p->l != NULL && p->r != NULL) // nađen, 2 djece
    {
        temp = findMin(p->r);
        p->el = temp->el;
        p->r = erase(p->el, p->r);
    }
    else // nađen, 0/1 djece
    {
        temp = p;
        if (p->l == NULL)
            p = p->r; // moguće isto NULL
        else
            p = p->l;
        free(temp);
    }
    return p;
}

int eraseAllFrom(Position p)
{
    if (p->l != NULL)
        eraseAllFrom(p->l);
    if (p->r != NULL)
        eraseAllFrom(p->r);
    
    free(p->l);
    p->l = NULL;
    free(p->r);
    p->r = NULL;

    return 0;
}

Position findMin(Position p)
{
    if (p == NULL) // ne bi se trebalo nikad dogoditi...?
        return NULL;

    if (p->l == NULL)
        return p;
    else
        return findMin(p->l);
}

Position findMax(Position p)
{
    if (p == NULL)
        return NULL;

    if (p->r == NULL)
        return p;
    else
        return findMax(p->r);
}

Position findSpec(int el, Position p)
{
    if (p == NULL)
        return NULL;
    if (el == p->el)
        return p;
    if (el < p->el)
        return findSpec(el, p->l);
    if (el > p->el)
        return findSpec(el, p->r);
    return NULL; // nepotrebno...? compiler upozorava...
}

int printInorder(Position p, int level)
{
    if (p == NULL)
        return 0;

    if (p->l != NULL)
    {
        printf("( ");
        printInorder(p->l, level + 1);
        printf(") ");
    }
    printf("%d ", p->el);
    if (p->r != NULL)
    {
        printf("( ");
        printInorder(p->r, level + 1);
        printf(") ");
    }

    return 0;
}

int printPreorder(Position p, int level)
{
    if (p == NULL)
        return 0;

    for (int i = 0; i < level; i++)
        printf("  ");
    printf("%d\n", p->el);

    level++;
    if (p->l != NULL)
        printPreorder(p->l, level);
    if (p->r != NULL)
        printPreorder(p->r, level);

    return 0;
}

int printPostorder(Position p, int level)
{
    if (p == NULL)
        return 0;

    level++;
    if (p->l != NULL)
        printPostorder(p->l, level);
    if (p->r != NULL)
        printPostorder(p->r, level);
    
    level--;
    for (int i = 0; i < level; i++)
        printf("  ");
    printf("%d\n", p->el);

    return 0;
}

int printLevelOrder(Position p)
{
    if (p == NULL)
        return 0;

    LevelMap mapHead = { 0 };
    PosMap lmp, temp1; // lmp - level map pos
    PosStack nsp, temp2; // nsp - num stack pos
    
    // root ćemo samo isprintati i ništa nećemo alocirati
    printf("%d\n", p->el);
    
    if (printLevelOrderPrepStacks(p, &mapHead, 0) == ALLOC_FAILED_CODE)
        return ALLOC_FAILED_CODE;
    lmp = mapHead.next;

    // bit će ekstra newline ako piše lmp != NULL
    // ...što znači da alociram višak, ali eto 
    while (lmp->next != NULL)
    {
        nsp = lmp->levelStackHead->next;
        while (nsp != NULL)
        {
            printf("%d ", nsp->el);
            nsp = nsp->next;
        }
        putchar('\n');
        lmp = lmp->next;
    }

    lmp = mapHead.next;
    while (lmp != NULL)
    {
        nsp = lmp->levelStackHead;
        while (nsp != NULL)
        {
            temp2 = nsp->next;
            free(nsp);
            nsp = temp2;
        }
        temp1 = lmp->next;
        free(lmp);
        lmp = temp1;
    }

    return 0;
}

int printLevelOrderPrepStacks(Position p, PosMap lmp, int level)
{
    int i;
    Position curr;
    PosMap levelMapHead = lmp;
    PosStack temp;

    // alociramo ekstra ako je potrebno, možda je druga instancija već stvorila razinu
    for (i = 0; i <= level; i++)
    {
        if (lmp->next == NULL)
        {
            lmp->next = (PosMap)malloc(sizeof(LevelMap));
            if (lmp->next == NULL)
            {
                perror(ALLOC_FAILED_MSG);
                return ALLOC_FAILED_CODE;
            }
            lmp->next->levelStackHead = (PosStack)malloc(sizeof(NumStack));
            if (lmp->next->levelStackHead == NULL)
            {
                perror(ALLOC_FAILED_MSG);
                return ALLOC_FAILED_CODE;
            }
        }
        lmp = lmp->next;
    }
    // lmp je sada na traženoj razini. dodajemo u stack, R -> L
    for (i = 0; i < 2; i++)
    {
        if (i == 0) curr = p->r;
        else curr = p->l;

        if (curr == NULL)
            continue;

        temp = (PosStack)malloc(sizeof(NumStack));
        if (temp == NULL)
        {
            perror(ALLOC_FAILED_MSG);
            return ALLOC_FAILED_CODE;
        }
        temp->el = curr->el;
        temp->next = lmp->levelStackHead->next;
        lmp->levelStackHead->next = temp;
    }

    level++;
    if (p->r != NULL)
        printLevelOrderPrepStacks(p->r, levelMapHead, level);
    if (p->l != NULL)
        printLevelOrderPrepStacks(p->l, levelMapHead, level);

    return 0;
}
