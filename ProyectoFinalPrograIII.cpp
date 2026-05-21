#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <cstdio>
#include <limits>
#include <ctime>
#include <sstream>
#include <direct.h>
#include <sys/stat.h>

using namespace std;


void guardarIndiceClientes();
void cargarClientes();
void guardarHistorial();

// ==========================================
// CARPETA DONDE SE GUARDAN LOS ARCHIVOS
// ==========================================

string carpetaDatos = "DATOS_SISTEMA";

// ==========================================
// CREAR CARPETA
// ==========================================

void crearCarpeta() {

    struct stat info;

    if(stat(carpetaDatos.c_str(), &info) != 0) {

        mkdir(carpetaDatos.c_str());
    }
}

// ==========================================
// OBTENER RUTA
// ==========================================

string obtenerRuta(string nombreArchivo) {

    return carpetaDatos + "/" + nombreArchivo;
}

// ==========================================
// ESTRUCTURA CLIENTE
// ==========================================

struct Cliente {

    string id;
    string nombre;
    string direccion;
    string telefono;
    string nit;

    string municipio;
    string departamento;
    string fechaRegistro;

    string tipoServicio;

    // AGUA
    float consumoM3;
    float tarifaM3;

    // LUZ
    float consumoKWH;
    float consumoSemanal;
    float consumoMensual;
    float tarifaKWH;

    // PAGOS
    float subtotal;
    float mora;
    float iva;
    float total;

    string fechaLimitePago;
    string fechaPagoReal;

    bool solvente;
};

// ==========================================
// LISTA ENLAZADA
// ==========================================

struct NodoCliente {

    Cliente dato;
    NodoCliente* siguiente;
};

NodoCliente* cabeza = NULL;

// ==========================================
// PILA
// ==========================================

struct NodoPila {

    string id;
    string fecha;   
    NodoPila* siguiente;
};

NodoPila* cima = NULL;

// ==========================================
// COLA
// ==========================================

struct NodoCola {

    string id;
    NodoCola* siguiente;
};

NodoCola* frente = NULL;
NodoCola* finalCola = NULL;

// ==========================================
// CORRELATIVOS
// ==========================================

int correlativoCliente = 1;
int correlativoFacturaAgua = 1;
int correlativoFacturaLuz = 1;

// ==========================================
// GENERAR IDS
// ==========================================

string generarIDCliente() {

    string id = "USER";

    if(correlativoCliente < 10)
        id += "00";
    else if(correlativoCliente < 100)
        id += "0";

    id += to_string(correlativoCliente);

    correlativoCliente++;

    return id;
}

string generarIDFacturaAgua() {

    string id = "FACAGUA";

    if(correlativoFacturaAgua < 10)
        id += "00";
    else if(correlativoFacturaAgua < 100)
        id += "0";

    id += to_string(correlativoFacturaAgua);

    correlativoFacturaAgua++;

    return id;
}

string generarIDFacturaLuz() {

    string id = "FACLUZ";

    if(correlativoFacturaLuz < 10)
        id += "00";
    else if(correlativoFacturaLuz < 100)
        id += "0";

    id += to_string(correlativoFacturaLuz);

    correlativoFacturaLuz++;

    return id;
}

// ==========================================
// CONVERTIR FECHA
// FORMATO DD/MM/AAAA
// ==========================================

time_t convertirFecha(string fecha) {

    tm tiempo = {};

    char separador;

    stringstream ss(fecha);

    ss >> tiempo.tm_mday
       >> separador
       >> tiempo.tm_mon
       >> separador
       >> tiempo.tm_year;

    tiempo.tm_mon -= 1;
    tiempo.tm_year -= 1900;

    return mktime(&tiempo);
}

// ==========================================
// FECHA ACTUAL
// ==========================================

string obtenerFechaActual() {

    time_t t = time(NULL);

    tm* tiempo = localtime(&t);

    char fecha[11];

    strftime(fecha,
             sizeof(fecha),
             "%d/%m/%Y",
             tiempo);

    return string(fecha);
}

// ==========================================
// VALIDAR ESTADO
// ==========================================

void validarEstadoCliente(Cliente& cliente) {

    // Ya pagó
    if(cliente.fechaPagoReal != "No pagado") {

        cliente.solvente = true;
        return;
    }

    // Aún no tiene factura
    if(cliente.fechaLimitePago == "Pendiente") {

        cliente.solvente = true;
        return;
    }

    time_t fechaActual =
        convertirFecha(obtenerFechaActual());

    time_t fechaLimite =
        convertirFecha(cliente.fechaLimitePago);

    // Si ya venció
    if(fechaActual > fechaLimite) {

        cliente.solvente = false;

    } else {

        cliente.solvente = true;
    }
}

// ==========================================
// INSERTAR CLIENTE
// ==========================================

void insertarCliente(Cliente cliente) {

    NodoCliente* nuevo = new NodoCliente();

    nuevo->dato = cliente;
    nuevo->siguiente = NULL;

    if(cabeza == NULL) {

        cabeza = nuevo;

    } else {

        NodoCliente* temp = cabeza;

        while(temp->siguiente != NULL) {

            temp = temp->siguiente;
        }

        temp->siguiente = nuevo;
    }
}

// ==========================================
// BUSCAR CLIENTE
// ==========================================

NodoCliente* buscarCliente(string id) {

    NodoCliente* temp = cabeza;

    while(temp != NULL) {

        if(temp->dato.id == id) {

            return temp;
        }

        temp = temp->siguiente;
    }

    return NULL;
}



void guardarHistorialArchivo(string id, string fecha) {

    string ruta = obtenerRuta("historial_pagos.txt");

    ofstream archivo(ruta.c_str(), ios::app);

    if(!archivo.is_open()) return;

    archivo << id << " | " << fecha << endl;

    archivo.close();
}
// ==========================================
// PILA
// ==========================================

void pushPila(string id, string fecha) {

    NodoPila* nuevo = new NodoPila();

    nuevo->id = id;
    nuevo->siguiente = cima;

    cima = nuevo;

    guardarHistorialArchivo(id, fecha);
}


//==========================================0
//CARGAR HISTORIAL
//==========================================
void cargarHistorial() {

    string ruta = obtenerRuta("historial_pagos.txt");

    ifstream archivo(ruta.c_str());

    if(!archivo.is_open()) return;

    string linea;

    while(getline(archivo, linea)) {

        if(linea.empty()) continue;

        stringstream ss(linea);

        string id, fecha;

        getline(ss, id, '|');
        getline(ss, fecha);

        // limpiar espacios 
        id.erase(0, id.find_first_not_of(" "));
        fecha.erase(0, fecha.find_first_not_of(" "));

        NodoPila* nuevo = new NodoPila();
        nuevo->id = id;
        nuevo->fecha = fecha;

        nuevo->siguiente = cima;
        cima = nuevo;
    }

    archivo.close();
}






void mostrarPila() {

    NodoPila* temp = cima;

    if(temp == NULL) {

        cout << "\nNo hay historial.\n";
        return;
    }

    cout << "\n======= HISTORIAL PAGOS =======\n";

    while(temp != NULL) {

        cout << "ID: " << temp->id
             << " | Fecha: " << temp->fecha << endl;

        temp = temp->siguiente;
    }
}

// ==========================================
// COLA
// ==========================================

void enqueue(string id) {

    NodoCola* nuevo = new NodoCola();

    nuevo->id = id;
    nuevo->siguiente = NULL;

    if(frente == NULL) {

        frente = nuevo;
        finalCola = nuevo;

    } else {

        finalCola->siguiente = nuevo;
        finalCola = nuevo;
    }
}

void mostrarCola() {

    NodoCola* temp = frente;

    if(temp == NULL) {

        cout << "\nNo hay clientes pendientes.\n";
        return;
    }

    cout << "\n======= CLIENTES PENDIENTES =======\n";

    while(temp != NULL) {

        cout << temp->id << endl;

        temp = temp->siguiente;
    }
}
// ==========================================
// Guardar Historial
//===========================================



// ==========================================
// ELIMINAR PENDIENTE
// ==========================================

void eliminarPendiente(string id) {

    NodoCola* temp = frente;
    NodoCola* anterior = NULL;

    while(temp != NULL) {

        if(temp->id == id) {

            if(anterior == NULL) {

                frente = temp->siguiente;

            } else {

                anterior->siguiente = temp->siguiente;
            }

            if(temp == finalCola) {

                finalCola = anterior;
            }

            delete temp;
            return;
        }

        anterior = temp;
        temp = temp->siguiente;
    }
}

// ==========================================
// CALCULAR TOTALES
// ==========================================

void calcularTotales(Cliente& cliente) {

    if(cliente.tipoServicio == "AGUA") {

        cliente.subtotal =
            cliente.consumoM3 *
            cliente.tarifaM3;

    } else {

        cliente.subtotal =
            cliente.consumoKWH *
            cliente.tarifaKWH;
    }

    cliente.mora = 15.00f;

    cliente.iva =
        cliente.subtotal * 0.05f;

    cliente.total =
        cliente.subtotal +
        cliente.mora +
        cliente.iva;
}

// ==========================================
// GUARDAR CLIENTE
// ==========================================

void guardarClienteArchivo(Cliente cliente) {

    validarEstadoCliente(cliente);

    string nombreArchivo =
        obtenerRuta(cliente.id + ".txt");

    ofstream archivo(nombreArchivo.c_str());

    if(!archivo.is_open()) {

        cout << "\nError creando archivo.\n";
        return;
    }

    archivo << "========================================\n";
    archivo << "          DATOS CLIENTE\n";
    archivo << "========================================\n\n";

    archivo << "ID: "
            << cliente.id << endl;

    archivo << "Nombre: "
            << cliente.nombre << endl;

    archivo << "Direccion: "
            << cliente.direccion << endl;

    archivo << "Telefono: "
            << cliente.telefono << endl;

    archivo << "NIT: "
            << cliente.nit << endl;

    archivo << "Municipio: "
            << cliente.municipio << endl;

    archivo << "Departamento: "
            << cliente.departamento << endl;

    archivo << "Fecha Registro: "
            << cliente.fechaRegistro << endl;

    archivo << "Tipo Servicio: "
            << cliente.tipoServicio << endl;

    archivo << fixed << setprecision(2);

    if(cliente.tipoServicio == "AGUA") {

        archivo << "\n--- CONSUMO AGUA ---\n";

        archivo << "Consumo m3: "
                << cliente.consumoM3 << endl;

        archivo << "Tarifa m3: Q"
                << cliente.tarifaM3 << endl;

    } else {

        archivo << "\n--- CONSUMO LUZ ---\n";

        archivo << "Consumo kWh: "
                << cliente.consumoKWH << endl;

        archivo << "Consumo semanal: "
                << cliente.consumoSemanal << endl;

        archivo << "Consumo mensual: "
                << cliente.consumoMensual << endl;

        archivo << "Tarifa kWh: Q"
                << cliente.tarifaKWH << endl;
    }

    archivo << "\n--- PAGOS ---\n";

    archivo << "Subtotal: Q"
            << cliente.subtotal << endl;

    archivo << "Costo Servicio: Q"
            << cliente.mora << endl;

    archivo << "IVA 5%: Q"
            << cliente.iva << endl;

    archivo << "Total: Q"
            << cliente.total << endl;

    archivo << "Fecha limite pago: "
            << cliente.fechaLimitePago << endl;

    archivo << "Fecha pago real: "
            << cliente.fechaPagoReal << endl;

    if(cliente.solvente)
        archivo << "Estado: SOLVENTE\n";
    else
        archivo << "Estado: INSOLVENTE\n";

    archivo.close();
}

// ==========================================
// REGISTRAR CLIENTE
// ==========================================

void registrarCliente() {

    Cliente cliente;

    string opcionServicio;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cliente.id = generarIDCliente();

    cout << "\nIngrese nombre: ";
    getline(cin, cliente.nombre);

    cout << "Ingrese direccion: ";
    getline(cin, cliente.direccion);

    cout << "Ingrese telefono: ";
    getline(cin, cliente.telefono);

    cout << "Ingrese NIT: ";
    getline(cin, cliente.nit);

    cout << "Ingrese municipio: ";
    getline(cin, cliente.municipio);

    cout << "Ingrese departamento: ";
    getline(cin, cliente.departamento);

    cout << "Ingrese fecha registro (DD/MM/AAAA): ";
    getline(cin, cliente.fechaRegistro);

    cout << "\n1. AGUA\n";
    cout << "2. LUZ\n";
    cout << "Seleccione servicio: ";
    getline(cin, opcionServicio);

    if(opcionServicio == "1") {

        cliente.tipoServicio = "AGUA";

        cout << "\nIngrese consumo m3: ";
        cin >> cliente.consumoM3;

        cout << "Ingrese tarifa por m3: ";
        cin >> cliente.tarifaM3;

        cliente.consumoKWH = 0;
        cliente.consumoSemanal = 0;
        cliente.consumoMensual = 0;
        cliente.tarifaKWH = 0;

    } else {

        cliente.tipoServicio = "LUZ";

        cout << "\nIngrese consumo kWh: ";
        cin >> cliente.consumoKWH;

        cout << "Ingrese consumo semanal: ";
        cin >> cliente.consumoSemanal;

        cout << "Ingrese consumo mensual: ";
        cin >> cliente.consumoMensual;

        cout << "Ingrese tarifa por kWh: ";
        cin >> cliente.tarifaKWH;

        cliente.consumoM3 = 0;
        cliente.tarifaM3 = 0;
    }

    calcularTotales(cliente);

    cliente.fechaLimitePago = "Pendiente";
    cliente.fechaPagoReal = "No pagado";

    cliente.solvente = true;

    insertarCliente(cliente);

    enqueue(cliente.id);

    guardarClienteArchivo(cliente);
    guardarIndiceClientes();

    cout << "\nCLIENTE REGISTRADO\n";
    cout << "ID: "
            << cliente.id << endl;
}

// ==========================================
// GENERAR FACTURA
// ==========================================

void generarFactura() {

    string id;

    cout << "\nIngrese ID cliente: ";
    cin >> id;

    NodoCliente* clienteNodo =
        buscarCliente(id);

    if(clienteNodo == NULL) {

        cout << "\nCliente no encontrado.\n";
        return;
    }

    Cliente& cliente =
        clienteNodo->dato;

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n');

    cout << "Ingrese fecha limite pago (DD/MM/AAAA): ";

    getline(cin,
            cliente.fechaLimitePago);

    cliente.fechaPagoReal =
        "No pagado";

   // validarEstadoCliente(cliente);

    string facturaID;

    if(cliente.tipoServicio == "AGUA")
        facturaID =
            generarIDFacturaAgua();
    else
        facturaID =
            generarIDFacturaLuz();

    string nombreArchivo =
        obtenerRuta(
            facturaID + ".txt");

    ofstream factura(
        nombreArchivo.c_str());

    if(!factura.is_open()) {

        cout << "\nError generando factura.\n";
        return;
    }

    factura << "========================================\n";

    if(cliente.tipoServicio == "AGUA")
        factura << " EMPRESA AGUA POTABLE\n";
    else
        factura << " EMPRESA ENERGIA ELECTRICA\n";

    factura << "========================================\n\n";

    factura << "Factura No: "
            << facturaID << endl;

    factura << "\n=========== DATOS CLIENTE ===========\n";

	factura << "ID: "
        << cliente.id << endl;

	factura << "Nombre: "
        << cliente.nombre << endl;

	factura << "Direccion: "
        << cliente.direccion << endl;

	factura << "Telefono: "
        << cliente.telefono << endl;

	factura << "NIT: "
        << cliente.nit << endl;

	factura << "Municipio: "
        << cliente.municipio << endl;

	factura << "Departamento: "
        << cliente.departamento << endl;
    factura << fixed << setprecision(2);
    
    factura << "\n=========== DETALLE PAGO ===========\n";

    factura << "\nSubtotal: Q"
            << cliente.subtotal << endl;

    factura << "Costo Servicio: Q"
            << cliente.mora << endl;

    factura << "IVA 5%: Q"
            << cliente.iva << endl;

    factura << "TOTAL: Q"
            << cliente.total << endl;

    factura << "\nFecha limite pago: "
            << cliente.fechaLimitePago << endl;

    if(cliente.solvente)
        factura << "Generada\n";
    else
        factura << "Generada\n";

    factura.close();

    guardarClienteArchivo(cliente);

    cout << "\nFACTURA GENERADA\n";
}

// ==========================================
// REGISTRAR PAGO
// ==========================================

void registrarPago() {

    string id;

    cout << "\nIngrese ID cliente: ";
    cin >> id;

    NodoCliente* clienteNodo = buscarCliente(id);

    if(clienteNodo == NULL) {
        cout << "\nCliente no encontrado.\n";
        return;
    }

    Cliente& cliente = clienteNodo->dato;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    // 🔴 MEJORA: fecha automática (evita errores de usuario)
    cliente.fechaPagoReal = obtenerFechaActual();

    // 🔴 recalcular estado correctamente
    validarEstadoCliente(cliente);

    // 🔴 actualizar archivo del cliente
    guardarClienteArchivo(cliente);

    // 🔴 quitar de cola de pendientes
    eliminarPendiente(cliente.id);

    // 🔴 historial de pagos
    pushPila(cliente.id, cliente.fechaPagoReal);

    cout << "\nPAGO REGISTRADO EXITOSAMENTE\n";
    cout << "Fecha de pago: " << cliente.fechaPagoReal << endl;

    if(cliente.solvente)
        cout << "Estado: SOLVENTE\n";
    else
        cout << "Estado: INSOLVENTE\n";
}



// ==========================================
// MOSTRAR CLIENTES
// ==========================================

void mostrarClientes() {

    NodoCliente* temp = cabeza;

    if(temp == NULL) {

        cout << "\nNo hay clientes.\n";
        return;
    }

    while(temp != NULL) {

        validarEstadoCliente(
            temp->dato);

        cout << "\n========================================\n";

        cout << "ID: "
                << temp->dato.id << endl;

        cout << "Nombre: "
                << temp->dato.nombre << endl;

        cout << "Servicio: "
                << temp->dato.tipoServicio << endl;

        cout << "Fecha Limite: "
                << temp->dato.fechaLimitePago
                << endl;

        cout << "Fecha Actual: "
                << obtenerFechaActual()
                << endl;

        cout << "Total: Q"
                << fixed
                << setprecision(2)
                << temp->dato.total
                << endl;

        if(temp->dato.solvente)
            cout << "Estado: SOLVENTE\n";
        else
            cout << "Estado: INSOLVENTE\n";

        temp = temp->siguiente;
    }
}

// ==========================================
// BUSCAR CLIENTE
// ==========================================

void buscarClienteMenu() {

    string id;

    cout << "\nIngrese ID cliente: ";
    cin >> id;

    NodoCliente* cliente =
        buscarCliente(id);

    if(cliente == NULL) {

        cout << "\nCliente no encontrado.\n";
        return;
    }

    validarEstadoCliente(
        cliente->dato);

    cout << "\n======= CLIENTE =======\n";

    cout << "Nombre: "
            << cliente->dato.nombre
            << endl;

    cout << "Direccion: "
            << cliente->dato.direccion
            << endl;

    cout << "Telefono: "
            << cliente->dato.telefono
            << endl;

    cout << "Servicio: "
            << cliente->dato.tipoServicio
            << endl;

    cout << "Fecha limite: "
            << cliente->dato.fechaLimitePago
            << endl;

    cout << "Fecha pago real: "
            << cliente->dato.fechaPagoReal
            << endl;

    if(cliente->dato.solvente)
        cout << "Estado: SOLVENTE\n";
    else
        cout << "Estado: INSOLVENTE\n";
}

// ==========================================
// LEER FACTURA
// ==========================================

void leerFactura() {

    string archivoNombre;

    cout << "\nIngrese nombre archivo: ";
    cin >> archivoNombre;

    string ruta =
        obtenerRuta(archivoNombre);

    ifstream archivo(ruta.c_str());

    if(!archivo.is_open()) {

        cout << "\nNo se pudo abrir archivo.\n";
        return;
    }

    string linea;

    while(getline(archivo, linea)) {

        cout << linea << endl;
    }

    archivo.close();
}

// ==========================================
// MODIFICAR CLIENTE
// ==========================================

void modificarCliente() {

    string id;

    cout << "\nIngrese ID cliente: ";
    cin >> id;

    NodoCliente* cliente =
        buscarCliente(id);

    if(cliente == NULL) {

        cout << "\nCliente no encontrado.\n";
        return;
    }

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n');

    cout << "Nuevo nombre: ";
    getline(cin,
            cliente->dato.nombre);

    cout << "Nueva direccion: ";
    getline(cin,
            cliente->dato.direccion);

    cout << "Nuevo telefono: ";
    getline(cin,
            cliente->dato.telefono);

    guardarClienteArchivo(
        cliente->dato);

    cout << "\nCLIENTE MODIFICADO\n";
}

// ==========================================
// ELIMINAR CLIENTE
// ==========================================

void eliminarCliente() {

    string id;

    cout << "\nIngrese ID cliente: ";
    cin >> id;

    NodoCliente* temp = cabeza;
    NodoCliente* anterior = NULL;

    while(temp != NULL) {

        if(temp->dato.id == id) {

            if(anterior == NULL)
                cabeza =
                    temp->siguiente;
            else
                anterior->siguiente =
                    temp->siguiente;

            string archivo =
                obtenerRuta(
                    id + ".txt");

            remove(archivo.c_str());

            delete temp;
            guardarIndiceClientes();

            cout << "\nCLIENTE ELIMINADO\n";

            return;
        }

        anterior = temp;
        temp = temp->siguiente;
    }

    cout << "\nCliente no encontrado.\n";
}

// ==========================================
// MENU
// ==========================================

void menu() {

    cout << "\n========================================\n";
    cout << " SISTEMA FACTURACION AGUA Y LUZ\n";
    cout << "========================================\n";

    cout << "1. Registrar Cliente\n";
    cout << "2. Generar Factura\n";
    cout << "3. Registrar Pago\n";
    cout << "4. Leer Factura\n";
    cout << "5. Modificar Cliente\n";
    cout << "6. Eliminar Cliente\n";
    cout << "7. Mostrar Clientes\n";
    cout << "8. Clientes Pendientes\n";
    cout << "9. Historial Pagos\n";
    cout << "10. Buscar Cliente\n";
    cout << "11. Salir\n";

    cout << "\nSeleccione opcion: ";
}



// ==========================================
// GUARDAR INDICE CLIENTES
// ==========================================

void guardarIndiceClientes() {

    string ruta =
        obtenerRuta("clientes.txt");

    ofstream archivo(ruta.c_str());

    NodoCliente* temp = cabeza;

    while(temp != NULL) {

        archivo << temp->dato.id << endl;

        temp = temp->siguiente;
    }

    archivo.close();
}

// ==========================================
// CARGAR CLIENTES DESDE ARCHIVOS
// ==========================================

void cargarClientes() {

    string ruta =
        obtenerRuta("clientes.txt");

    ifstream indice(ruta.c_str());

    if(!indice.is_open()) {

        return;
    }

    string id;

    while(getline(indice, id)) {

        string archivoCliente =
            obtenerRuta(id + ".txt");

        ifstream archivo(
            archivoCliente.c_str());

        if(!archivo.is_open()) {

            continue;
        }

        Cliente cliente;

        string linea;

        while(getline(archivo, linea)) {

            if(linea.find("ID: ") == 0)
                cliente.id = linea.substr(4);

            else if(linea.find("Nombre: ") == 0)
                cliente.nombre = linea.substr(8);

            else if(linea.find("Direccion: ") == 0)
                cliente.direccion = linea.substr(11);

            else if(linea.find("Telefono: ") == 0)
                cliente.telefono = linea.substr(10);

            else if(linea.find("NIT: ") == 0)
                cliente.nit = linea.substr(5);

            else if(linea.find("Municipio: ") == 0)
                cliente.municipio = linea.substr(11);

            else if(linea.find("Departamento: ") == 0)
                cliente.departamento = linea.substr(14);

            else if(linea.find("Fecha Registro: ") == 0)
                cliente.fechaRegistro = linea.substr(17);

            else if(linea.find("Tipo Servicio: ") == 0)
                cliente.tipoServicio = linea.substr(linea.find(":") + 2);

            else if(linea.find("Consumo m3: ") == 0)
                cliente.consumoM3 =
                    stof(linea.substr(12));

            else if(linea.find("Tarifa m3: Q") == 0)
                cliente.tarifaM3 =
                    stof(linea.substr(13));

            else if(linea.find("Consumo kWh: ") == 0)
                cliente.consumoKWH =
                    stof(linea.substr(14));

            else if(linea.find("Consumo semanal: ") == 0)
                cliente.consumoSemanal =
                    stof(linea.substr(19));

            else if(linea.find("Consumo mensual: ") == 0)
                cliente.consumoMensual =
                    stof(linea.substr(19));

            else if(linea.find("Tarifa kWh: Q") == 0)
                cliente.tarifaKWH =
                    stof(linea.substr(14));

            else if(linea.find("Subtotal: Q") == 0)
                cliente.subtotal =
                    stof(linea.substr(11));

            else if(linea.find("Costo Servicio: Q") == 0)
                cliente.mora =
                    stof(linea.substr(19));

            else if(linea.find("IVA 5%: Q") == 0)
                cliente.iva =
                    stof(linea.substr(10));

            else if(linea.find("Total: Q") == 0)
                cliente.total =
                    stof(linea.substr(8));

            else if(linea.find("Fecha limite pago: ") == 0)
                cliente.fechaLimitePago = linea.substr(linea.find(":") + 2);

            else if(linea.find("Fecha pago real: ") == 0)
                cliente.fechaPagoReal = linea.substr(linea.find(":") + 2);

            else if(linea.find("Estado: ") == 0) {

                string estado =
                    linea.substr(9);

                cliente.solvente =
                    (estado == "SOLVENTE");
            }
        }

        insertarCliente(cliente);

        archivo.close();
    }

    indice.close();
}



// ==========================================
// ACTUALIZAR CORRELATIVOS
// ==========================================

void actualizarCorrelativos() {

    NodoCliente* temp = cabeza;

    int maxCliente = 0;

    while(temp != NULL) {

        string id = temp->dato.id;

        int numero =
            stoi(id.substr(4));

        if(numero > maxCliente) {

            maxCliente = numero;
        }

        temp = temp->siguiente;
    }

    correlativoCliente =
        maxCliente + 1;

    // FACTURAS

    int maxAgua = 0;
    int maxLuz = 0;

    for(int i = 1; i <= 9999; i++) {

        string agua =
            obtenerRuta(
                "FACAGUA00" +
                to_string(i) +
                ".txt");

        ifstream archivoAgua(
            agua.c_str());

        if(archivoAgua.is_open()) {

            maxAgua = i;

            archivoAgua.close();
        }

        string luz =
            obtenerRuta(
                "FACLUZ00" +
                to_string(i) +
                ".txt");

        ifstream archivoLuz(
            luz.c_str());

        if(archivoLuz.is_open()) {

            maxLuz = i;

            archivoLuz.close();
        }
    }

    correlativoFacturaAgua =
        maxAgua + 1;

    correlativoFacturaLuz =
        maxLuz + 1;
}

// ==========================================
// MAIN
// ==========================================

int main() {

    crearCarpeta();
	cargarClientes();
	cargarHistorial();
	actualizarCorrelativos();
    int opcion;

    do {

        menu();

        cin >> opcion;

        switch(opcion) {

            case 1:
                registrarCliente();
                break;

            case 2:
                generarFactura();
                break;

            case 3:
                registrarPago();
                break;

            case 4:
                leerFactura();
                break;

            case 5:
                modificarCliente();
                break;

            case 6:
                eliminarCliente();
                break;

            case 7:
                mostrarClientes();
                break;

            case 8:
                mostrarCola();
                break;

            case 9:
                mostrarPila();
                break;

            case 10:
                buscarClienteMenu();
                break;

            case 11:
                cout << "\nSaliendo...\n";
                break;

            default:
                cout << "\nOpcion invalida.\n";
        }

    } while(opcion != 11);

    return 0;
}