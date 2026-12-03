/*
 * explorador_afinidad.c - Calculadora modular convertida en explorador de
 * afinidad vocacional (Nivel AVANZADO)
 *
 * Conserva la estructura de la calculadora: un menu que se repite hasta elegir
 * salir, funciones que SOLO calculan (devuelven valores, sin printf) y funciones
 * que SOLO muestran, y main como director que decide a cual llamar.
 *
 * Menu: 1. Registrar mis puntajes de interes   2. Ver mis puntajes
 *       3. Ver la linea con mayor afinidad     4. Ver el ranking de lineas
 *       5. Salir
 *
 * Lineas: 0 Desarrollo de Software | 1 Redes y Seguridad
 *         2 Datos e IA             | 3 Gestion y TI
 * (por dentro las lineas son los indices 0 a 3; al usuario se le muestran por
 * nombre, y el puntaje de la linea i vive en puntajes[i]: esa relacion
 * indice -> linea es la que el ranking NO debe perder.)
 *
 * Los datos son personales de quien lo usa y no se guardan: viven solo mientras
 * el programa esta abierto. Usa datos ficticios al probar.
 *
 * Verificacion con sanitizers:
 *   gcc -g -Wall -Wextra -fsanitize=address,undefined -o explorador explorador_afinidad.c
 *
 * Acentos: los textos van en UTF-8. En Windows main activa la pagina de codigos
 * UTF-8 de la consola (SetConsoleOutputCP); guarda este archivo como UTF-8.
 *
 * ---------------------------------------------------------------------------
 * DECISIONES DE DISENO
 *
 * Sin variables globales: el arreglo de puntajes nace en main y viaja por
 * parametros. Los nombres de las lineas no estan en un arreglo global sino
 * detras de la funcion NombreLinea, que los devuelve por retorno.
 *
 * Funciones de 15 lineas o menos: cada una hace UNA cosa, asi cabe en pantalla,
 * se prueba sola y se puede explicar en una frase. main solo reparte el trabajo.
 *
 * Por que el menu NO usa LeerOpcion: el enunciado base pide que, ante una opcion
 * invalida, el programa lo informe y VUELVA A MOSTRAR el menu. LeerOpcion, en
 * cambio, repite solo la pregunta (es lo que conviene al pedir un puntaje, donde
 * no tiene sentido volver al menu). Por eso el menu usa PedirOpcionMenu (basada
 * en LeerEntero) y deja que el default del switch informe y el do-while de main
 * muestre el menu otra vez.
 *
 * Empates y puntajes en cero:
 *  - Mayor afinidad: IndiceMayor devuelve solo el primer maximo, asi que
 *    ContarIguales detecta si hay empate y se nombran TODAS las empatadas; nunca
 *    se elige una por su posicion en la lista. Si el maximo es 0 no hay senal y
 *    se dice asi.
 *  - Ranking: usa "puestos de competencia": si dos lineas empatan comparten
 *    puesto (1, 1, 3, 4).
 *  - Porcentaje: con total 0 devuelve 0.0 en vez de dividir entre cero.
 *
 * TABLA DE PRUEBAS (datos ficticios)
 * Tipo     | Entrada                              | Resultado esperado
 * ---------+--------------------------------------+---------------------------------
 * Normal   | 1 con 5,3,3,0 y luego 2              | porcentajes 45.45, 27.27, 27.27, 0.00
 * Normal   | opcion 3 tras 5,3,3,0                | "podrias explorar primero":
 *          |                                      | Desarrollo de Software (5 de 5)
 * Normal   | opcion 4 tras 5,3,3,0                | puestos 1, 2, 2, 4
 * Limite   | puntajes 0,0,0,0 y luego 2, 3, 4     | 0.00% en todas; opcion 3 dice
 *          |                                      | que no hay senal; ranking en
 *          |                                      | empate (puesto 1 las cuatro)
 * Limite   | puntajes 5,5,5,5 y luego 3, 2        | empate de las 4 lineas; 25.00% c/u
 * Limite   | puntajes 3,3,1,0 y luego 3           | empate entre Desarrollo y Redes
 * Limite   | puntaje 0 y puntaje 5 aceptados      | ambos extremos validos
 * Invalido | opcion del menu 9, 0, x, -1, 2.5     | "Opcion no valida" y vuelve el menu
 * Invalido | puntaje 6, -1, abc, 2.5              | se repite la pregunta; no hay
 *          |                                      | bucle infinito con letras
 * Invalido | opciones 2, 3, 4 antes de registrar  | "Primero registra tus puntajes"
 * Reuso    | registrar dos veces                  | el segundo registro reemplaza al primero
 * Fin      | cierre de la entrada (EOF)           | termina sin bucle infinito
 */

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define NUM_LINEAS 4
#define PUNTAJE_MAX 5

/* ====================== Entrada: leer y validar ========================== */

/* Descarta lo que quede en la linea. Devuelve 1 si sobro algo que no era
 * espacio (por ejemplo el ".5" de "2.5"). Razon: sin limpiar, una letra queda en
 * el buffer y scanf la vuelve a leer para siempre (bucle infinito). */
int LimpiarEntrada(void)
{
    int c, sobra = 0;

    while ((c = getchar()) != '\n' && c != EOF) {
        if (c != ' ' && c != '\t' && c != '\r') {
            sobra = 1;
        }
    }
    return sobra;
}

/* Lee un entero. Devuelve 1 si el usuario escribio un entero limpio y 0 si no.
 * Revisa el valor de scanf: si es EOF la entrada se cerro y repetir la pregunta
 * seria un bucle infinito, asi que termina. */
int LeerEntero(int *valor)
{
    int r = scanf("%d", valor);

    if (r == EOF) {
        printf("\nSe cerró la entrada de datos. Fin del programa.\n");
        exit(1);
    }
    if (r != 1) {
        LimpiarEntrada();
        return 0;
    }
    return !LimpiarEntrada();
}

/* Pide un entero entre minimo y maximo y repite la pregunta hasta lograrlo.
 * Devuelve el valor valido. while con bandera: los intentos los decide el
 * usuario. No muestra el menu: solo valida. */
int LeerOpcion(int minimo, int maximo)
{
    int valor = 0;
    int valido = 0;

    while (!valido) {
        if (LeerEntero(&valor) && valor >= minimo && valor <= maximo) {
            valido = 1;
        } else {
            printf("  -> Escribe un número entero entre %d y %d: ", minimo, maximo);
        }
    }
    return valor;
}

/* ======================= Funciones que SOLO calculan ===================== */

/* Recibe el indice de una linea y devuelve su nombre. Reemplaza a un arreglo
 * global de nombres (prohibido). No imprime: solo entrega el texto. */
const char *NombreLinea(int i)
{
    switch (i) {
        case 0:  return "Desarrollo de Software";
        case 1:  return "Redes y Seguridad";
        case 2:  return "Datos e IA";
        case 3:  return "Gestión y TI";
        default: return "(línea desconocida)";
    }
}

/* Recibe el indice de una linea y devuelve el ancho que debe usarse con "%-*s"
 * para que el nombre ocupe 24 COLUMNAS. printf cuenta bytes, y una vocal con
 * tilde ocupa 2 en UTF-8, asi que se suma 1 por cada byte de continuacion
 * (los que empiezan con bits 10). Sin esto las tablas salen desalineadas. */
int AnchoNombre(int i)
{
    const unsigned char *s = (const unsigned char *)NombreLinea(i);
    int ancho = 24;

    for (; *s != '\0'; s++) {
        if ((*s & 0xC0) == 0x80) {
            ancho++;
        }
    }
    return ancho;
}

/* Recibe los puntajes y devuelve su suma. Es el denominador del porcentaje.
 * No imprime: el que la llame decide que hacer con el numero. */
int SumaPuntajes(const int p[], int n)
{
    int i, suma = 0;

    for (i = 0; i < n; i++) {
        suma += p[i];
    }
    return suma;
}

/* Recibe un puntaje y el total; devuelve que porcentaje del total representa.
 * Con total 0 devuelve 0.0 para no dividir entre cero. No imprime. */
double Porcentaje(int puntaje, int total)
{
    if (total <= 0) {
        return 0.0;
    }
    return 100.0 * puntaje / total;
}

/* Recibe los puntajes y devuelve el INDICE del primer maximo. Devuelve el
 * indice (y no el valor) para poder saber de que linea se trata. Con empate solo
 * da el primero: quien la use debe revisar los empates con ContarIguales. */
int IndiceMayor(const int p[], int n)
{
    int i, mayor = 0;

    for (i = 1; i < n; i++) {
        if (p[i] > p[mayor]) {
            mayor = i;
        }
    }
    return mayor;
}

/* Recibe los puntajes y un valor; devuelve cuantas lineas tienen ese valor.
 * Sirve para detectar empates. No imprime. */
int ContarIguales(const int p[], int n, int valor)
{
    int i, cuantas = 0;

    for (i = 0; i < n; i++) {
        if (p[i] == valor) {
            cuantas++;
        }
    }
    return cuantas;
}

/* Recibe las direcciones de dos enteros y los intercambia. Existe aparte para
 * que el ordenamiento de ConstruirRanking quepa en 15 lineas. No imprime. */
void Intercambiar(int *a, int *b)
{
    int aux = *a;

    *a = *b;
    *b = aux;
}

/* Recibe los puntajes y llena orden[] con los INDICES de las lineas de mayor a
 * menor puntaje. Se ordenan los indices (no los puntajes) para no perder la
 * relacion linea <-> puntaje. orden debe tener espacio para n elementos. La
 * comparacion estricta (<) mantiene el orden original en los empates. No imprime. */
void ConstruirRanking(const int p[], int n, int orden[])
{
    int i, j;

    for (i = 0; i < n; i++) {
        orden[i] = i;
    }
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (p[orden[j]] < p[orden[j + 1]]) {
                Intercambiar(&orden[j], &orden[j + 1]);
            }
        }
    }
}

/* ======================= Funciones que SOLO muestran ===================== */

/* Muestra las opciones. Separada de main para que el menu se pueda cambiar sin
 * tocar la logica. */
void MostrarMenu(void)
{
    printf("\n===== EXPLORADOR DE AFINIDAD VOCACIONAL =====\n");
    printf("  1. Registrar mis puntajes de interés\n");
    printf("  2. Ver mis puntajes\n");
    printf("  3. Ver la línea con mayor afinidad\n");
    printf("  4. Ver el ranking de líneas\n");
    printf("  5. Salir\n");
}

/* Pide un puntaje de 0 a PUNTAJE_MAX por linea y lo guarda en p[]. Es la unica
 * funcion que lee: captura los datos y nada mas. for porque las lineas son n
 * (conocido). La validacion la hace LeerOpcion. */
void RegistrarPuntajes(int p[], int n)
{
    int i;

    printf("\nPuntúa tu interés de 0 (nada) a %d (muchísimo):\n", PUNTAJE_MAX);
    for (i = 0; i < n; i++) {
        printf("  %-*s [0-%d]: ", AnchoNombre(i), NombreLinea(i), PUNTAJE_MAX);
        p[i] = LeerOpcion(0, PUNTAJE_MAX);
    }
}

/* Muestra cada puntaje con su porcentaje del interes total (dos decimales). */
void MostrarPuntajes(const int p[], int n)
{
    int i;
    int total = SumaPuntajes(p, n);

    printf("\n--- Tus puntajes de interés (0 a %d) ---\n", PUNTAJE_MAX);
    for (i = 0; i < n; i++) {
        printf("  %-*s %d   (%.2f%% de tu interés total)\n",
               AnchoNombre(i), NombreLinea(i), p[i], Porcentaje(p[i], total));
    }
}

/* Escribe los nombres de las lineas que tienen exactamente ese puntaje. Se
 * separa para que MostrarMayorAfinidad no pase de 15 lineas. */
void MostrarEmpatadas(const int p[], int n, int valor)
{
    int i, ya = 0;

    for (i = 0; i < n; i++) {
        if (p[i] == valor) {
            printf("%s%s", ya ? " / " : "", NombreLinea(i));
            ya = 1;
        }
    }
}

/* Presenta el caso de empate: dice el puntaje compartido y nombra todas las
 * lineas empatadas, sin escoger una por su posicion en la lista. */
void MostrarEmpate(const int p[], int n, int valor)
{
    printf("\nTus puntajes más altos empatan (%d de %d): ", valor, PUNTAJE_MAX);
    MostrarEmpatadas(p, n, valor);
    printf(".\nPodrías explorar cualquiera de ellas primero.\n");
}

/* Presenta la linea de mayor afinidad SIEMPRE como exploracion, nunca como
 * diagnostico. Tres casos excluyentes: sin senal (todo 0), una sola linea, o
 * empate (se nombran todas). */
void MostrarMayorAfinidad(const int p[], int n)
{
    int mayor = IndiceMayor(p, n);

    if (p[mayor] == 0) {
        printf("\nTodos tus puntajes son 0: aún no hay una señal. Prueba con una "
               "mini-actividad de cada línea y vuelve a registrar.\n");
    } else if (ContarIguales(p, n, p[mayor]) == 1) {
        printf("\nPodrías explorar primero: %s (puntaje %d de %d).\n",
               NombreLinea(mayor), p[mayor], PUNTAJE_MAX);
    } else {
        MostrarEmpate(p, n, p[mayor]);
    }
    printf("Es una sugerencia para explorar, no un diagnóstico ni una decisión.\n");
}

/* Muestra el ranking. Los empates comparten puesto: si una linea tiene menos
 * puntaje que la anterior, su puesto es su posicion; si no, repite el puesto. */
void MostrarRanking(const int p[], int n)
{
    int orden[NUM_LINEAS];
    int i, puesto = 1;

    ConstruirRanking(p, n, orden);
    printf("\n--- Ranking de líneas ---\n");
    for (i = 0; i < n; i++) {
        if (i > 0 && p[orden[i]] < p[orden[i - 1]]) {
            puesto = i + 1;
        }
        printf("  %d. %-*s %d\n", puesto, AnchoNombre(orden[i]),
               NombreLinea(orden[i]), p[orden[i]]);
    }
}

/* ================== Menu: pedir, despachar, mostrar ====================== */

/* En Windows activa UTF-8 en la consola para que los acentos se vean bien; en
 * otros sistemas no hace nada. Separada para no ensuciar main. */
void ConfigurarConsola(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

/* Pide la opcion del menu y la devuelve. Si no es un entero limpio devuelve -1,
 * que cae en el default de MostrarOpcion: asi toda opcion invalida (texto,
 * decimal, fuera de rango) se informa en un solo lugar. */
int PedirOpcionMenu(void)
{
    int opcion;

    printf("Seleccione una opción: ");
    if (!LeerEntero(&opcion)) {
        return -1;
    }
    return opcion;
}

/* Muestra lo que corresponde a las opciones 2 a 5 o avisa que la opcion no es
 * valida. switch porque se compara UN entero contra valores exactos. */
void MostrarOpcion(int opcion, const int p[], int n)
{
    switch (opcion) {
        case 2: MostrarPuntajes(p, n);      break;
        case 3: MostrarMayorAfinidad(p, n); break;
        case 4: MostrarRanking(p, n);       break;
        case 5: printf("\nGracias por explorar. Recuerda: es un punto de partida, "
                       "no una decisión.\n"); break;
        default: printf("\nOpción no válida. Elige un número del 1 al 5.\n");
    }
}

/* Ejecuta la opcion elegida y devuelve si ya hay puntajes registrados (1) o no
 * (0). Ver, comparar y rankear no tienen sentido antes de registrar, por eso se
 * bloquean con un aviso. El flag registrado distingue "aun no registro" de
 * "registro todo en 0", que son situaciones diferentes. */
int EjecutarOpcion(int opcion, int p[], int n, int registrado)
{
    if (opcion == 1) {
        RegistrarPuntajes(p, n);
        return 1;
    }
    if (opcion >= 2 && opcion <= 4 && !registrado) {
        printf("\nPrimero registra tus puntajes (opción 1).\n");
        return registrado;
    }
    MostrarOpcion(opcion, p, n);
    return registrado;
}

/* ============================== main ===================================== */

/* main solo reparte el trabajo. do-while porque el menu debe mostrarse al menos
 * una vez y repetirse hasta que el usuario elija 5. */
int main(void)
{
    int puntajes[NUM_LINEAS] = {0};
    int registrado = 0;
    int opcion;

    ConfigurarConsola();
    do {
        MostrarMenu();
        opcion = PedirOpcionMenu();
        registrado = EjecutarOpcion(opcion, puntajes, NUM_LINEAS, registrado);
    } while (opcion != 5);
    return 0;
}
