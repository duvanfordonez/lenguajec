#include <stdio.h>

int main(int argc, char *argv[]) {
	int n, suma = 0;
	printf("Ingrese un número: \n> ");
	scanf("%d", &n);
	printf("\nSerie Fibonacci hasta %d: ", n);
	for (int i = 0; i < n; i++) {
		int  a, b, c;
		if (i == 0) a = 1, b = 0, c = 0;
		else c = b, b = a, a = b + c;
		printf("%d ", a);
		if (i % 2 == 1) suma += a;
	}
	printf("\nSuma de F pares: %d", suma);
	return 0;
}
