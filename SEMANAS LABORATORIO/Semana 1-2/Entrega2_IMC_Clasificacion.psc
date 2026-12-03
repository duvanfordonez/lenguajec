Algoritmo CalculoIMC
	Definir peso, altura, imc Como Real
	
	Escribir "Ingrese su peso en kilogramos:"
	Leer peso
	Escribir "Ingrese su altura en metros:"
	Leer altura
	
	imc <- peso / (altura * altura)
	Escribir "Su Índice de Masa Corporal (IMC) es: ", imc
	
	Si imc < 18.5 Entonces
		Escribir "Clasificación: bajo peso"
	SiNo
		Si imc < 25 Entonces
			Escribir "Clasificación: peso normal"
		SiNo
			Escribir "Clasificación: sobrepeso"
		FinSi
	FinSi
FinAlgoritmo
