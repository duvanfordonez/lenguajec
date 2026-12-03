Algoritmo PromedioTresNumeros
	Definir num1, num2, num3, promedio Como Real
	
	Escribir "Ingrese el primer número:"
	Leer num1
	Escribir "Ingrese el segundo número:"
	Leer num2
	Escribir "Ingrese el tercer número:"
	Leer num3
	
	promedio <- (num1 + num2 + num3) / 3
	Escribir "El promedio es: ", promedio
	
	Si promedio > 10 Entonces
		Escribir "El promedio es mayor que 10"
	SiNo
		Si promedio < 10 Entonces
			Escribir "El promedio es menor que 10"
		SiNo
			Escribir "El promedio es igual a 10"
		FinSi
	FinSi
FinAlgoritmo
