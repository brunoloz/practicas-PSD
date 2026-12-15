# Programación de Sistemas Distribuidos 

Repositorio con las prácticas desarrolladas en C para la asignatura de **Programación de Sistemas Distribuidos**, centradas en la comunicación entre procesos, concurrencia y computación paralela.

---

## Práctica 1: Sistema de juegos on-line con Sockets (`Conecta-3x3`)
* **Finalidad:** Implementar la arquitectura cliente-servidor para permitir partidas remotas simultáneas de 3 jugadores en el juego *Conecta-3x3*, delegando toda la lógica y validación en el servidor mientras los clientes actúan como interfaces ligeras.
* **Estrategia:** Desarrollo de comunicación a bajo nivel sobre TCP/IP intercambiando mensajes estructurados en tres partes (código de estado, longitud + mensaje textual y estado del tablero). Para soportar múltiples partidas en paralelo, el servidor crea un hilo (*thread*) independiente por cada grupo de tres jugadores conectados.
* **Concepto de la asignatura:** Programación en red mediante **Sockets** en C, arquitectura **Cliente-Servidor** y gestión de concurrencia básica mediante **hilos (*multithreading*)**.

---

## Práctica 2: Sistema de juegos on-line con Servicios Web (`Conecta-3x3`)
* **Finalidad:** Migrar la capa de comunicaciones del sistema *Conecta-3x3* de sockets puros a una arquitectura orientada a servicios remotos, manteniendo las mismas reglas de juego pero abstraendo el transporte de datos.
* **Estrategia:** Uso de **gSOAP** (`soapcpp2`) para generar los *stubs* del cliente y esqueletos del servidor, permitiendo invocar operaciones remotas (`register`, `getStatus`, `insertChip`) y transmitir estructuras complejas (`tBlock`, `tMessage`) directamente. En el servidor concurrente (un hilo por petición), se protege el acceso al array global de partidas mediante exclusión mutua y sincronización de turnos.
* **Concepto de la asignatura:** **Servicios Web (SOAP/RPC)**, serialización (*marshalling/unmarshalling*) y **sincronización avanzada de hilos** en memoria compartida mediante **mutex** y **variables de condición** (`pthread_cond_wait` / `pthread_cond_broadcast`).

---

## Práctica 3: Paralelización de `El Juego de la Vida` con MPI
* **Finalidad:** Acelerar el cómputo de la simulación celular de Conway sobre un tablero toroidal (con visualización gráfica en SDL y eventos de catástrofe) distribuyendo la carga de trabajo entre múltiples nodos/CPUs.
* **Estrategia:** Implementación de un patrón **Master-Worker** utilizando aritmética de punteros para enviar únicamente las filas necesarias a cada *worker* (incluyendo las filas frontera superior e inferior para calcular vecindades). Soporta dos políticas de reparto: **estática** (división equitativa inicial entre los $n-1$ *workers*) y **dinámica** (asignación por bloques de tamaño `grainSize` a demanda según terminan los procesos).
* **Concepto de la asignatura:** Computación paralela en sistemas de memoria distribuida mediante paso de mensajes (**MPI**), modelo **Master-Worker** y balanceo de carga (**distribución estática vs. dinámica**).

---
Realizado por: Bruno Lozano Clemente

> ⚠️ **Warning:** Este es un proyecto universitario, publicado con el objetivo de registrar el trabajo realizado en la asignatura. **No se recomienda a otros estudiantes copiarlo.** Copiarlo impide que aprendas lo que las prácticas pretenden enseñar.
