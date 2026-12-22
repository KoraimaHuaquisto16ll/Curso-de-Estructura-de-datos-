// Sistema de reservas de pasajes con archivos en C++
// Estructura de Datos - 2026-II - FINESI - UNA Puno
// Autora: Mirella Koraima Huaquisto Soncco
//
// Archivos que usa el sistema (uno por cada técnica del tema):
//   rutas.csv     -> texto CSV, solo lectura         (getline + stringstream)
//   asientos.dat  -> binario, registros fijos        (read / write / seekg / seekp)
//   reservas.txt  -> texto CSV, se agrega al final   (ios::app)
//   reporte_rutaN.txt -> texto, generado con un filtro (entrada -> filtro -> salida)

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstring>
using namespace std;

const int CAP = 12;                          // asientos por ruta
const string ARCH_RUTAS    = "rutas.csv";
const string ARCH_ASIENTOS = "asientos.dat";
const string ARCH_RESERVAS = "reservas.txt";

// ---------- Estructuras ----------
struct Ruta {
    int id;
    string origen, destino, fecha, hora;
    double precio;
};

// Registro de tamaño fijo: por eso el nombre es char[30] y no string
struct Asiento {
    int ruta;
    int numero;
    int ocupado;                             // 0 = libre, 1 = ocupado
    char pasajero[30];
};

// ---------- Utilidades de entrada ----------
int leerEntero(const string& mensaje) {
    string linea;
    while (true) {
        cout << mensaje;
        getline(cin, linea);
        try { return stoi(linea); }
        catch (...) { cout << "  Ingrese un numero valido.\n"; }
    }
}

// Si no existe rutas.csv (por ejemplo, al ejecutar desde otra carpeta), se crea con rutas de ejemplo
void crearRutasPorDefecto() {
    ifstream prueba(ARCH_RUTAS);
    if (prueba.is_open()) return;
    ofstream out(ARCH_RUTAS);
    out << "id,origen,destino,fecha,hora,precio\n"
        << "1,Puno,Arequipa,2026-12-20,08:00,35.00\n"
        << "2,Puno,Cusco,2026-12-20,21:30,40.00\n"
        << "3,Puno,Juliaca,2026-12-21,06:30,8.50\n"
        << "4,Puno,Tacna,2026-12-22,19:00,70.00\n";
    cout << "Se creo " << ARCH_RUTAS << " con rutas de ejemplo\n";
}

// ---------- 1. Leer rutas desde un CSV ----------
vector<Ruta> cargarRutas() {
    vector<Ruta> rutas;
    ifstream archivo(ARCH_RUTAS);
    if (!archivo.is_open()) {                // siempre verificar la apertura
        cout << "Error: no se encontro " << ARCH_RUTAS << "\n";
        return rutas;
    }
    string linea, id, origen, destino, fecha, hora, precio;
    getline(archivo, linea);                 // salta el encabezado
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);              // la línea se trata como un flujo
        getline(ss, id, ',');     getline(ss, origen, ',');
        getline(ss, destino, ','); getline(ss, fecha, ',');
        getline(ss, hora, ',');   getline(ss, precio);
        rutas.push_back({stoi(id), origen, destino, fecha, hora, stod(precio)});
    }
    return rutas;
}

void mostrarRutas(const vector<Ruta>& rutas) {
    cout << "\n ID  Origen -> Destino        Fecha       Hora   Precio\n";
    cout << "---------------------------------------------------------\n";
    for (const Ruta& r : rutas)
        cout << " " << r.id << "   " << r.origen << " -> " << r.destino
             << "\t" << r.fecha << "  " << r.hora << "  S/ " << r.precio << "\n";
}

// ---------- 2. Archivo binario de asientos ----------
// Si no existe, se crea con todos los asientos libres: n rutas x CAP asientos.
void crearAsientosSiNoExiste(int nRutas) {
    ifstream prueba(ARCH_ASIENTOS, ios::binary);
    if (prueba.is_open()) return;            // ya existe: no se toca
    ofstream out(ARCH_ASIENTOS, ios::binary);
    for (int r = 1; r <= nRutas; r++)
        for (int n = 1; n <= CAP; n++) {
            Asiento a{};                     // todo en cero
            a.ruta = r; a.numero = n; a.ocupado = 0;
            out.write((char*)&a, sizeof(a));
        }
    cout << "Se creo " << ARCH_ASIENTOS << " (" << nRutas * CAP << " registros de "
         << sizeof(Asiento) << " bytes)\n";
}

// Posición en bytes del asiento 'numero' de la ruta 'ruta'  (acceso directo)
streampos posicion(int ruta, int numero) {
    int k = (ruta - 1) * CAP + (numero - 1); // número de registro, desde 0
    return (streampos)k * sizeof(Asiento);
}

void mostrarAsientos(int ruta) {
    ifstream in(ARCH_ASIENTOS, ios::binary);
    if (!in) { cout << "No se pudo abrir " << ARCH_ASIENTOS << "\n"; return; }
    in.seekg(posicion(ruta, 1));             // salta directo al bloque de la ruta
    Asiento a;
    cout << "\nAsientos de la ruta " << ruta << "  ([NN] libre, [XX] ocupado)\n";
    for (int i = 0; i < CAP && in.read((char*)&a, sizeof(a)); i++) {
        if (a.ocupado) cout << "[XX] ";
        else cout << "[" << (a.numero < 10 ? "0" : "") << a.numero << "] ";
        if ((i + 1) % 4 == 0) cout << "\n";
    }
}

// ---------- 3. Reservas: texto CSV, se agrega al final ----------
int contarReservas() {
    ifstream in(ARCH_RESERVAS);
    int n = 0; string linea;
    while (getline(in, linea)) n++;          // si no existe, devuelve 0
    return n;
}

void reservar(const vector<Ruta>& rutas) {
    int idRuta = leerEntero("Ruta (ID): ");
    if (idRuta < 1 || idRuta > (int)rutas.size()) { cout << "Ruta inexistente.\n"; return; }
    mostrarAsientos(idRuta);
    int num = leerEntero("Numero de asiento: ");
    if (num < 1 || num > CAP) { cout << "Asiento fuera de rango.\n"; return; }
    cout << "Nombre del pasajero: ";
    string nombre; getline(cin, nombre);
    for (char& c : nombre) if (c == ',') c = ' ';   // la coma separa campos del CSV
    if (nombre.empty()) { cout << "Nombre vacio.\n"; return; }

    fstream f(ARCH_ASIENTOS, ios::in | ios::out | ios::binary);  // leer y escribir
    if (!f) { cout << "No se pudo abrir " << ARCH_ASIENTOS << "\n"; return; }

    streampos pos = posicion(idRuta, num);
    Asiento a;
    f.seekg(pos);                            // ir directo al registro
    f.read((char*)&a, sizeof(a));
    if (a.ocupado) { cout << "El asiento " << num << " ya esta ocupado.\n"; return; }

    a.ocupado = 1;
    strncpy(a.pasajero, nombre.c_str(), sizeof(a.pasajero) - 1);
    a.pasajero[sizeof(a.pasajero) - 1] = '\0';
    f.seekp(pos);                            // volver al mismo registro y sobrescribirlo
    f.write((char*)&a, sizeof(a));
    f.close();

    int codigo = contarReservas() + 1;
    ofstream log(ARCH_RESERVAS, ios::app);   // agrega sin borrar lo anterior
    log << codigo << "," << idRuta << "," << num << "," << nombre << ","
        << rutas[idRuta - 1].precio << endl;
    cout << "\nReserva R" << codigo << " confirmada: " << nombre << ", asiento " << num
         << ", " << rutas[idRuta - 1].origen << " -> " << rutas[idRuta - 1].destino << "\n";
}

// ---------- 4. Búsqueda secuencial en reservas.txt ----------
void buscarReserva() {
    int buscado = leerEntero("Codigo de reserva (numero): ");
    ifstream in(ARCH_RESERVAS);
    if (!in) { cout << "Aun no hay reservas.\n"; return; }
    string linea, codigo, ruta, asiento, nombre, precio;
    while (getline(in, linea)) {
        stringstream ss(linea);
        getline(ss, codigo, ','); getline(ss, ruta, ',');
        getline(ss, asiento, ','); getline(ss, nombre, ','); getline(ss, precio);
        if (stoi(codigo) == buscado) {
            cout << "Encontrada: R" << codigo << " | ruta " << ruta << " | asiento "
                 << asiento << " | " << nombre << " | S/ " << precio << "\n";
            return;
        }
    }
    cout << "No existe la reserva R" << buscado << "\n";
}

// ---------- 5. Reporte: archivo de entrada -> filtro -> archivo de salida ----------
void generarReporte() {
    int idRuta = leerEntero("Ruta (ID) para el reporte: ");
    ifstream in(ARCH_RESERVAS);
    if (!in) { cout << "Aun no hay reservas.\n"; return; }
    string nombreArchivo = "reporte_ruta" + to_string(idRuta) + ".txt";
    ofstream out(nombreArchivo);
    string linea, codigo, ruta, asiento, nombre, precio;
    int pasajeros = 0; double total = 0;
    out << "REPORTE DE LA RUTA " << idRuta << "\n";
    while (getline(in, linea)) {
        stringstream ss(linea);
        getline(ss, codigo, ','); getline(ss, ruta, ',');
        getline(ss, asiento, ','); getline(ss, nombre, ','); getline(ss, precio);
        if (stoi(ruta) == idRuta) {          // filtro
            out << "R" << codigo << "  asiento " << asiento << "  " << nombre
                << "  S/ " << precio << "\n";
            pasajeros++; total += stod(precio);
        }
    }
    out << "Pasajeros: " << pasajeros << "   Total recaudado: S/ " << total << "\n";
    out.close();
    cout << "Reporte generado en " << nombreArchivo << " (" << pasajeros
         << " pasajeros, S/ " << total << ")\n";
}

// ---------- Menú ----------
int main() {
    crearRutasPorDefecto();
    vector<Ruta> rutas = cargarRutas();
    if (rutas.empty()) return 1;
    crearAsientosSiNoExiste((int)rutas.size());

    int op;
    do {
        cout << "\n===== SISTEMA DE RESERVAS DE PASAJES =====\n"
             << "1. Ver rutas\n2. Ver asientos de una ruta\n3. Reservar pasaje\n"
             << "4. Buscar reserva\n5. Generar reporte de una ruta\n0. Salir\n";
        op = leerEntero("Opcion: ");
        switch (op) {
            case 1: mostrarRutas(rutas); break;
            case 2: {
                int r = leerEntero("Ruta (ID): ");
                if (r >= 1 && r <= (int)rutas.size()) mostrarAsientos(r);
                else cout << "Ruta inexistente.\n";
                break;
            }
            case 3: reservar(rutas); break;
            case 4: buscarReserva(); break;
            case 5: generarReporte(); break;
            case 0: cout << "Datos guardados en disco. Hasta pronto.\n"; break;
            default: cout << "Opcion invalida.\n";
        }
    } while (op != 0);
    return 0;
}	
