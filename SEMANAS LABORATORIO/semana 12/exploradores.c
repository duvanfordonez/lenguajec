/*
 * Practica 10 - Novena Entrega - Nivel Avanzado
 * Registro anonimo de exploracion vocacional (datos ficticios / anonimos).
 *
 * Sin variables globales. Compilar con sanitizers:
 *   gcc -std=c99 -Wall -Wextra -fsanitize=address,undefined exploradores.c -o exploradores
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define EXPLORADORES   5
#define LINEAS         4
#define MAX_ALIAS      20     /* tamano maximo del alias (sin el '\0') */
#define BUFFER         128    /* buffer de lectura, mayor que cualquier campo */
#define PUNTAJE_MIN    0
#define PUNTAJE_MAX    5
#define EDAD_MIN       10
#define EDAD_MAX       100
#define SIN_SUGERENCIA (-1)   /* valor centinela: ninguna linea sugerida */

/* Estructura anidada: agrupa los 4 puntajes porque son una unidad logica
 * ("los intereses") que se calcula y se muestra junta. */
typedef struct {
    int puntajes[LINEAS];
} Intereses;

/* Estructura principal: un registro por persona. Usa alias (no nombre real)
 * para que el registro sea anonimo. linea_sugerida guarda un INDICE de linea
 * (o SIN_SUGERENCIA), asi no se duplica el texto del nombre de la linea. */
typedef struct {
    char alias[MAX_ALIAS + 1];
    int edad;
    Intereses intereses;
    int linea_sugerida;
} Explorador;

/* Devuelve el nombre de la linea sin usar un arreglo global. */
static const char *NombreLinea(int l)
{
    switch (l) {
        case 0:  return "Desarrollo de Software";
        case 1:  return "Redes y Seguridad";
        case 2:  return "Datos e IA";
        default: return "Gestion y TI";
    }
}

/* Lee una linea completa de forma segura: fgets limita la lectura al tamano
 * del buffer (no hay desbordamiento) y se descarta el resto si la linea era
 * mas larga, para que no contamine la siguiente lectura. */
static void LeerLinea(char *buf, size_t n)
{
    if (fgets(buf, (int)n, stdin) == NULL) {      /* fin de entrada */
        printf("\nEntrada finalizada.\n");
        exit(1);
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
}

/* Quita espacios al inicio y al final para detectar entradas "vacias". */
static void Recortar(char *s)
{
    size_t ini = 0, fin = strlen(s);
    while (s[ini] != '\0' && isspace((unsigned char)s[ini]))
        ini++;
    while (fin > ini && isspace((unsigned char)s[fin - 1]))
        fin--;
    memmove(s, s + ini, fin - ini);
    s[fin - ini] = '\0';
}

/* Pide un entero en [min, max]. Ciclo while(1): no se sabe cuantos intentos
 * hara la persona; solo se sale cuando el valor es valido. */
static int LeerEntero(const char *mensaje, int min, int max)
{
    char buf[BUFFER];
    while (1) {
        printf("%s (%d-%d): ", mensaje, min, max);
        LeerLinea(buf, sizeof buf);
        char *fin;
        errno = 0;
        long v = strtol(buf, &fin, 10);
        while (*fin != '\0' && isspace((unsigned char)*fin))
            fin++;
        if (fin == buf || *fin != '\0' || errno == ERANGE)
            printf("  Entrada no valida: escribe un numero entero.\n");
        else if (v < min || v > max)
            printf("  Fuera de rango: debe estar entre %d y %d.\n", min, max);
        else
            return (int)v;
    }
}

/* Compara alias sin distinguir mayusculas/minusculas. */
static int AliasIguales(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

static int AliasRepetido(const Explorador *lista, int n, const char *alias)
{
    for (int i = 0; i < n; i++)          /* revisa solo los ya registrados */
        if (AliasIguales(lista[i].alias, alias))
            return 1;
    return 0;
}

/* Pide un alias hasta que no sea vacio, no sea muy largo y no se repita. */
static void LeerAlias(const Explorador *lista, int n, char *destino)
{
    char buf[BUFFER];
    while (1) {
        printf("Alias (no uses tu nombre real): ");
        LeerLinea(buf, sizeof buf);
        Recortar(buf);
        if (buf[0] == '\0')
            printf("  El alias no puede estar vacio.\n");
        else if (strlen(buf) > MAX_ALIAS)
            printf("  Alias muy largo (maximo %d caracteres).\n", MAX_ALIAS);
        else if (AliasRepetido(lista, n, buf))
            printf("  Ese alias ya existe. Elige otro.\n");
        else {
            strcpy(destino, buf);        /* seguro: longitud ya validada */
            return;
        }
    }
}

/* Recibe puntero porque modifica el registro. 'previos' solo se lee. */
static void LeerExplorador(Explorador *e, const Explorador *previos, int n)
{
    char msg[BUFFER];
    LeerAlias(previos, n, e->alias);
    e->edad = LeerEntero("Edad", EDAD_MIN, EDAD_MAX);
    for (int l = 0; l < LINEAS; l++) {   /* un puntaje por cada linea */
        snprintf(msg, sizeof msg, "Interes en %s", NombreLinea(l));
        e->intereses.puntajes[l] = LeerEntero(msg, PUNTAJE_MIN, PUNTAJE_MAX);
    }
    e->linea_sugerida = SIN_SUGERENCIA;
}

/* Calcula la linea de mayor puntaje. Si el maximo se repite, NO sugiere. */
static void CalcularLineaSugerida(Explorador *e)
{
    int mejor = 0;
    for (int l = 1; l < LINEAS; l++)     /* candidato al maximo */
        if (e->intereses.puntajes[l] > e->intereses.puntajes[mejor])
            mejor = l;

    int repetidos = 0;                   /* cuantas lineas igualan el maximo */
    for (int l = 0; l < LINEAS; l++)
        if (e->intereses.puntajes[l] == e->intereses.puntajes[mejor])
            repetidos++;

    e->linea_sugerida = (repetidos == 1) ? mejor : SIN_SUGERENCIA;
}

/* Puntero constante: solo muestra, no debe modificar el registro. */
static void MostrarExplorador(const Explorador *e)
{
    printf("\nAlias: %s | Edad: %d\n", e->alias, e->edad);
    for (int l = 0; l < LINEAS; l++)
        printf("  %-24s %d\n", NombreLinea(l), e->intereses.puntajes[l]);
    if (e->linea_sugerida == SIN_SUGERENCIA)
        printf("  Hay empate en el puntaje maximo: no se sugiere una sola "
               "linea. Podrias explorar varias.\n");
    else
        printf("  Podrias explorar: %s.\n", NombreLinea(e->linea_sugerida));
}

/* Arreglo de contadores: contadores[l] = cuantos exploradores apuntan a la
 * linea l. Devuelve cuantos quedaron sin sugerencia (empate). */
static int ContarLineas(const Explorador *lista, int n, int contadores[LINEAS])
{
    int sin_sugerencia = 0;
    for (int l = 0; l < LINEAS; l++)
        contadores[l] = 0;               /* se reinicia antes de contar */
    for (int i = 0; i < n; i++) {
        if (lista[i].linea_sugerida == SIN_SUGERENCIA)
            sin_sugerencia++;
        else
            contadores[lista[i].linea_sugerida]++;
    }
    return sin_sugerencia;
}

/* Ordena INDICES (no los contadores) para no perder que linea es cada una.
 * Insercion estable: en empates se mantiene el orden original. */
static void OrdenarRanking(const int contadores[LINEAS], int orden[LINEAS])
{
    for (int i = 0; i < LINEAS; i++)
        orden[i] = i;
    for (int i = 1; i < LINEAS; i++) {
        int actual = orden[i];
        int j = i - 1;
        while (j >= 0 && contadores[orden[j]] < contadores[actual]) {
            orden[j + 1] = orden[j];
            j--;
        }
        orden[j + 1] = actual;
    }
}

static void MostrarRanking(const int contadores[LINEAS], const int orden[LINEAS],
                           int sin_sugerencia)
{
    printf("\n--- Ranking de lineas (exploradores que apuntan a cada una) ---\n");
    int puesto = 1;
    for (int i = 0; i < LINEAS; i++) {
        /* Mismo conteo = mismo puesto (empate explicito). */
        if (i > 0 && contadores[orden[i]] != contadores[orden[i - 1]])
            puesto = i + 1;
        printf("%d. %-24s %d explorador%s\n", puesto, NombreLinea(orden[i]),
               contadores[orden[i]], contadores[orden[i]] == 1 ? "" : "es");
    }
    if (sin_sugerencia > 0)
        printf("Sin una sola linea sugerida (empate): %d\n", sin_sugerencia);
    printf("\nEsto es una exploracion colectiva, no un diagnostico ni una "
           "decision.\n");
}

int main(void)
{
    Explorador lista[EXPLORADORES];
    int contadores[LINEAS];
    int orden[LINEAS];

    for (int i = 0; i < EXPLORADORES; i++) {
        printf("\n=== Explorador %d de %d ===\n", i + 1, EXPLORADORES);
        LeerExplorador(&lista[i], lista, i);
        CalcularLineaSugerida(&lista[i]);
    }

    printf("\n--- Listado ---");
    for (int i = 0; i < EXPLORADORES; i++)
        MostrarExplorador(&lista[i]);

    int sin_sugerencia = ContarLineas(lista, EXPLORADORES, contadores);
    OrdenarRanking(contadores, orden);
    MostrarRanking(contadores, orden, sin_sugerencia);
    return 0;
}
