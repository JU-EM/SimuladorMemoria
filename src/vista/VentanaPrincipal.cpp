#include "VentanaPrincipal.h"
#include "Componentes.h"
#include "Graficos.h"
#include "Iconos.h"
#include "Tema.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------------
// Utilidades locales
// ---------------------------------------------------------------------
static QString nombreDe(const std::vector<Proceso>& ps, int idx) {
    return (idx >= 0 && idx < (int)ps.size()) ? QString::fromStdString(ps[idx].nombre) : "—";
}

static QString porcentaje(double v) { return QString::number(v, 'f', 1) + "%"; }

static QTableWidgetItem* celda(const QString& texto, bool centrado = true) {
    auto* it = new QTableWidgetItem(texto);
    it->setFlags(it->flags() & ~Qt::ItemIsEditable);
    if (centrado) it->setTextAlignment(Qt::AlignCenter);
    return it;
}

static QTableWidget* nuevaTabla(const QStringList& cabeceras) {
    auto* t = new QTableWidget(0, cabeceras.size());
    t->setHorizontalHeaderLabels(cabeceras);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(40);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setShowGrid(false);
    t->setFocusPolicy(Qt::NoFocus);
    return t;
}

static void ajustarAlto(QTableWidget* t) {
    int h = t->horizontalHeader()->height() + 6;
    for (int r = 0; r < t->rowCount(); ++r) h += t->rowHeight(r);
    t->setFixedHeight(std::max(h, 80));
}

static QLabel* etiquetaCampo(const QString& t) {
    auto* l = new QLabel(t);
    l->setObjectName("campo");
    return l;
}

// =====================================================================
//                         CONSTRUCCIÓN
// =====================================================================
VentanaPrincipal::VentanaPrincipal(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Simulador de Gestión de Espacio Libre en Memoria");
    resize(1440, 900);

    auto* central = new QWidget;
    auto* h = new QHBoxLayout(central);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(0);
    h->addWidget(crearBarraLateral());

    auto* derecha = new QWidget;
    derecha->setObjectName("pagina");
    auto* v = new QVBoxLayout(derecha);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);
    v->addWidget(crearBarraSuperior());

    paginas_ = new QStackedWidget;
    paginas_->addWidget(envolverEnScroll(crearPaginaConfiguracion()));
    paginas_->addWidget(envolverEnScroll(crearPaginaSimulacion()));
    paginas_->addWidget(envolverEnScroll(crearPaginaResultados()));
    paginas_->addWidget(envolverEnScroll(crearPaginaTeoria()));
    v->addWidget(paginas_, 1);
    h->addWidget(derecha, 1);
    setCentralWidget(central);

    temporizador_ = new QTimer(this);
    connect(temporizador_, &QTimer::timeout, this, &VentanaPrincipal::avanzarAutomatico);

    // Al abrir: cargar el ejemplo y simular para que el tablero no aparezca vacío
    cargarEjemplo(false);
    simular();
    irAPagina(PagSimulacion);
}

QWidget* VentanaPrincipal::envolverEnScroll(QWidget* contenido) {
    auto* sc = new QScrollArea;
    sc->setWidgetResizable(true);
    sc->setFrameShape(QFrame::NoFrame);
    contenido->setObjectName("pagina");
    sc->setWidget(contenido);
    return sc;
}

void VentanaPrincipal::irAPagina(int pagina) {
    paginas_->setCurrentIndex(pagina);
    if (auto* b = grupoNav_->button(pagina)) b->setChecked(true);
}

// ---------------------------------------------------------------------
// Barra lateral
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearBarraLateral() {
    barraLateral_ = new QFrame;
    barraLateral_->setObjectName("sidebar");
    barraLateral_->setFixedWidth(232);
    auto* v = new QVBoxLayout(barraLateral_);
    v->setContentsMargins(0, 0, 0, 12);
    v->setSpacing(0);

    auto* filaLogo = new QHBoxLayout;
    filaLogo->setContentsMargins(22, 0, 0, 0);
    auto* icono = new QLabel;
    icono->setPixmap(Iconos::crear("memoria", Tema::coral, 26).pixmap(26, 26));
    auto* logo = new QLabel("Simu<b>Mem</b>");
    logo->setObjectName("logo");
    filaLogo->addWidget(icono);
    filaLogo->addSpacing(6);
    filaLogo->addWidget(logo);
    filaLogo->addStretch();
    v->addLayout(filaLogo);

    grupoNav_ = new QButtonGroup(this);
    grupoNav_->setExclusive(true);

    auto seccion = [&](const QString& t) {
        auto* l = new QLabel(t);
        l->setObjectName("seccion");
        v->addWidget(l);
    };
    auto boton = [&](int id, const QString& texto, const QString& icono, QLabel* insignia = nullptr) {
        auto* b = new QPushButton(texto);
        b->setObjectName("nav");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        QIcon ic = Iconos::crear(icono, Tema::textoSuave, 18);
        b->setIcon(ic);
        b->setIconSize(QSize(18, 18));
        if (insignia) {
            auto* hl = new QHBoxLayout(b);
            hl->setContentsMargins(0, 0, 16, 0);
            hl->addStretch();
            insignia->setFixedHeight(18);
            insignia->setAlignment(Qt::AlignCenter);
            hl->addWidget(insignia, 0, Qt::AlignVCenter);
        }
        grupoNav_->addButton(b, id);
        v->addWidget(b);
    };

    seccion("PRINCIPAL");
    insigniaProcesos_ = new QLabel("0");
    insigniaProcesos_->setObjectName("insignia");
    insigniaProcesos_->setStyleSheet("background:#02C58D;");
    boton(PagConfig, "Configuración", "ajustes", insigniaProcesos_);
    boton(PagSimulacion, "Simulación", "tablero");
    boton(PagResultados, "Resultados", "grafico");
    seccion("EXTRAS");
    auto* nuevo = new QLabel("GUÍA");
    nuevo->setObjectName("insignia");
    nuevo->setStyleSheet("background:#F5A623;");
    boton(PagTeoria, "Teoría y fórmulas", "libro", nuevo);
    v->addStretch();

    auto* pie = new QLabel("Sistemas Operativos\nGestión de memoria");
    pie->setObjectName("ayuda");
    pie->setContentsMargins(22, 0, 0, 0);
    v->addWidget(pie);

    connect(grupoNav_, &QButtonGroup::idClicked, this, [this](int id) { paginas_->setCurrentIndex(id); });
    return barraLateral_;
}

// ---------------------------------------------------------------------
// Barra superior (coral)
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearBarraSuperior() {
    auto* barra = new QFrame;
    barra->setObjectName("topbar");
    barra->setFixedHeight(62);
    auto* h = new QHBoxLayout(barra);
    h->setContentsMargins(16, 0, 22, 0);
    h->setSpacing(14);

    auto* menu = new QToolButton;
    menu->setObjectName("menu");
    menu->setIcon(Iconos::crear("menu", Qt::white, 22));
    menu->setIconSize(QSize(22, 22));
    menu->setCursor(Qt::PointingHandCursor);
    connect(menu, &QToolButton::clicked, this, [this] { barraLateral_->setVisible(!barraLateral_->isVisible()); });
    h->addWidget(menu);

    auto* btnSimular = new QPushButton("  Simular");
    btnSimular->setObjectName("btnTop");
    btnSimular->setIcon(Iconos::crear("play", Qt::white, 12));
    btnSimular->setCursor(Qt::PointingHandCursor);
    connect(btnSimular, &QPushButton::clicked, this, &VentanaPrincipal::simular);
    h->addWidget(btnSimular);

    auto* btnConfig = new QPushButton("Editar procesos");
    btnConfig->setObjectName("btnTop");
    btnConfig->setCursor(Qt::PointingHandCursor);
    connect(btnConfig, &QPushButton::clicked, this, [this] { irAPagina(PagConfig); });
    h->addWidget(btnConfig);
    h->addStretch();

    auto* texto = new QLabel("Simulador de gestión de espacio libre · Sistemas Operativos");
    texto->setObjectName("topTexto");
    h->addWidget(texto);
    auto* avatar = new QLabel("JR");
    avatar->setObjectName("avatar");
    avatar->setFixedSize(34, 34);
    avatar->setAlignment(Qt::AlignCenter);
    h->addWidget(avatar);
    return barra;
}

// ---------------------------------------------------------------------
// Página 1: Configuración
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaConfiguracion() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(0);

    auto* banda = new BandaEncabezado("Configuración",
        "Defina la memoria, las políticas de asignación y de planificación, y los procesos");
    banda->setFixedHeight(84);
    v->addWidget(banda);

    auto* cuerpo = new QHBoxLayout;
    cuerpo->setContentsMargins(22, 20, 22, 0);
    cuerpo->setSpacing(20);

    // ---- Tarjeta: memoria y políticas ----
    auto* tMem = new Tarjeta("Memoria y políticas");
    tMem->setFixedWidth(380);
    auto* form = new QFormLayout;
    form->setVerticalSpacing(12);
    form->setHorizontalSpacing(14);
    form->setLabelAlignment(Qt::AlignLeft);

    cbTipo_ = new QComboBox;
    cbTipo_->addItems({"Particiones dinámicas", "Particiones fijas"});
    spS_ = new QSpinBox;
    spS_->setRange(1, 1000000);
    spS_->setValue(1000);
    spS_->setSuffix(" KB");
    edParticiones_ = new QLineEdit("100, 200, 300, 400");
    edParticiones_->setPlaceholderText("Ej.: 100, 200, 300, 400");
    lbSuma_ = new QLabel;
    lbSuma_->setObjectName("ayuda");
    lbSuma_->setWordWrap(true);
    cbPolMemoria_ = new QComboBox;
    cbPolMemoria_->addItems({"Primer Ajuste", "Mejor Ajuste", "Peor Ajuste"});
    cbPolCPU_ = new QComboBox;
    cbPolCPU_->addItems({"FCFS", "SJF (no expulsivo)", "SRTF (expulsivo)", "Prioridad (no expulsivo)", "Round Robin"});
    cbPolCPU_->setCurrentIndex(4);
    spQuantum_ = new QSpinBox;
    spQuantum_->setRange(1, 100);
    spQuantum_->setValue(2);

    form->addRow(etiquetaCampo("Tipo de partición"), cbTipo_);
    form->addRow(etiquetaCampo("Tamaño de memoria S"), spS_);
    form->addRow(etiquetaCampo("Particiones s_i (KB)"), edParticiones_);
    form->addRow(QString(), lbSuma_);
    form->addRow(etiquetaCampo("Política de memoria"), cbPolMemoria_);
    form->addRow(etiquetaCampo("Planificación de CPU"), cbPolCPU_);
    form->addRow(etiquetaCampo("Quantum q"), spQuantum_);
    tMem->contenido()->addLayout(form);

    auto* ayuda = new QLabel(
        "<b>Fijas:</b> S = Σ s<sub>i</sub>; un proceso ocupa toda la partición (aparece FI).<br>"
        "<b>Dinámicas:</b> el bloque se corta a la medida (FI = 0) y los huecos se fusionan al liberar.");
    ayuda->setObjectName("ayuda");
    ayuda->setWordWrap(true);
    tMem->contenido()->addSpacing(6);
    tMem->contenido()->addWidget(ayuda);
    tMem->contenido()->addStretch();

    auto* filaEj = new QHBoxLayout;
    auto* ejDin = new QPushButton("Ejemplo dinámico");
    ejDin->setObjectName("secundario");
    auto* ejFijo = new QPushButton("Ejemplo fijo");
    ejFijo->setObjectName("secundario");
    filaEj->addWidget(ejDin);
    filaEj->addWidget(ejFijo);
    tMem->contenido()->addLayout(filaEj);

    auto* btnSim = new QPushButton("  Simular");
    btnSim->setObjectName("primario");
    btnSim->setIcon(Iconos::crear("play", Qt::white, 12));
    btnSim->setCursor(Qt::PointingHandCursor);
    tMem->contenido()->addWidget(btnSim);
    cuerpo->addWidget(tMem, 0, Qt::AlignTop);

    // ---- Tarjeta: procesos ----
    auto* tProc = new Tarjeta("Procesos");
    auto* nota = new QLabel("Doble clic en una celda para editarla");
    nota->setObjectName("ayuda");
    tProc->cabecera()->addWidget(nota);

    tablaEntrada_ = nuevaTabla({"Proceso", "Tamaño m (KB)", "Llegada a", "Ráfaga r", "Prioridad π"});
    tablaEntrada_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed |
                                   QAbstractItemView::AnyKeyPressed);
    tablaEntrada_->setFocusPolicy(Qt::StrongFocus);
    tablaEntrada_->setMinimumHeight(380);
    tProc->contenido()->addWidget(tablaEntrada_);

    auto* filaBtn = new QHBoxLayout;
    auto* bAgregar = new QPushButton("  Agregar proceso");
    bAgregar->setObjectName("primario");
    bAgregar->setIcon(Iconos::crear("mas", Qt::white, 12));
    auto* bEliminar = new QPushButton("  Eliminar seleccionado");
    bEliminar->setObjectName("secundario");
    bEliminar->setIcon(Iconos::crear("basura", Tema::coral, 14));
    auto* bLimpiar = new QPushButton("Limpiar todo");
    bLimpiar->setObjectName("secundario");
    filaBtn->addWidget(bAgregar);
    filaBtn->addWidget(bEliminar);
    filaBtn->addStretch();
    filaBtn->addWidget(bLimpiar);
    tProc->contenido()->addLayout(filaBtn);
    cuerpo->addWidget(tProc, 1);
    v->addLayout(cuerpo);
    v->addStretch();

    // ---- Conexiones ----
    connect(cbTipo_, &QComboBox::currentIndexChanged, this, [this] { actualizarControlesConfig(); });
    connect(cbPolCPU_, &QComboBox::currentIndexChanged, this, [this] { actualizarControlesConfig(); });
    connect(edParticiones_, &QLineEdit::textChanged, this, [this] { actualizarControlesConfig(); });
    connect(ejDin, &QPushButton::clicked, this, [this] { cargarEjemplo(false); });
    connect(ejFijo, &QPushButton::clicked, this, [this] { cargarEjemplo(true); });
    connect(btnSim, &QPushButton::clicked, this, &VentanaPrincipal::simular);
    connect(bAgregar, &QPushButton::clicked, this, [this] {
        int n = tablaEntrada_->rowCount() + 1;
        agregarFilaProceso(QString("P%1").arg(n), 100, 0, 3, 1);
    });
    connect(bEliminar, &QPushButton::clicked, this, [this] {
        int r = tablaEntrada_->currentRow();
        if (r >= 0) tablaEntrada_->removeRow(r);
        insigniaProcesos_->setText(QString::number(tablaEntrada_->rowCount()));
    });
    connect(bLimpiar, &QPushButton::clicked, this, [this] {
        tablaEntrada_->setRowCount(0);
        insigniaProcesos_->setText("0");
    });

    actualizarControlesConfig();
    return pagina;
}

void VentanaPrincipal::actualizarControlesConfig() {
    bool fija = cbTipo_->currentIndex() == 1;
    spS_->setEnabled(!fija);
    edParticiones_->setEnabled(fija);
    spQuantum_->setEnabled(cbPolCPU_->currentIndex() == 4);

    int suma = 0;
    const QStringList partes = edParticiones_->text().split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
    for (const QString& s : partes) suma += s.toInt();
    lbSuma_->setText(fija ? QString("S = Σ s<sub>i</sub> = <b>%1 KB</b> (%2 particiones)").arg(suma).arg(partes.size())
                          : QString("En dinámicas no se usan particiones predefinidas"));
}

void VentanaPrincipal::agregarFilaProceso(const QString& nombre, int m, int a, int r, int prioridad) {
    int fila = tablaEntrada_->rowCount();
    tablaEntrada_->insertRow(fila);
    auto* itNombre = new QTableWidgetItem(nombre);
    itNombre->setTextAlignment(Qt::AlignCenter);
    tablaEntrada_->setItem(fila, 0, itNombre);
    const int valores[] = {m, a, r, prioridad};
    for (int c = 0; c < 4; ++c) {
        auto* it = new QTableWidgetItem;
        it->setData(Qt::EditRole, valores[c]);     // int → el editor es un QSpinBox
        it->setTextAlignment(Qt::AlignCenter);
        tablaEntrada_->setItem(fila, c + 1, it);
    }
    insigniaProcesos_->setText(QString::number(tablaEntrada_->rowCount()));
}

void VentanaPrincipal::cargarEjemplo(bool fijo) {
    tablaEntrada_->setRowCount(0);
    // nombre, m_j, a_j, r_j, pi_j
    agregarFilaProceso("P1", 250, 0, 2, 3);
    agregarFilaProceso("P2", 300, 0, 7, 3);
    agregarFilaProceso("P3", 250, 0, 2, 3);
    agregarFilaProceso("P4", 300, 0, 2, 2);
    agregarFilaProceso("P5", 100, 2, 4, 5);
    agregarFilaProceso("P6", 400, 2, 4, 3);
    agregarFilaProceso("P7",  50, 2, 4, 1);

    cbTipo_->setCurrentIndex(fijo ? 1 : 0);
    spS_->setValue(1000);
    edParticiones_->setText("100, 200, 300, 400");
    cbPolMemoria_->setCurrentIndex(fijo ? 1 : 0);
    cbPolCPU_->setCurrentIndex(4);
    spQuantum_->setValue(2);
    actualizarControlesConfig();
}

bool VentanaPrincipal::leerEntrada(ConfigSimulacion& cfg, std::vector<Proceso>& ps, QString& error) const {
    cfg.tipo = cbTipo_->currentIndex() == 1 ? TipoParticion::Fija : TipoParticion::Dinamica;
    cfg.S = spS_->value();
    cfg.politicaMemoria = static_cast<Politica>(cbPolMemoria_->currentIndex());
    cfg.politicaCPU = static_cast<PoliticaCPU>(cbPolCPU_->currentIndex());
    cfg.quantum = spQuantum_->value();
    cfg.particiones.clear();
    if (cfg.tipo == TipoParticion::Fija) {
        const QStringList partes = edParticiones_->text().split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
        for (const QString& s : partes) {
            bool ok = false;
            int v = s.toInt(&ok);
            if (!ok || v <= 0) { error = "Partición inválida: \"" + s + "\""; return false; }
            cfg.particiones.push_back(v);
        }
    }

    ps.clear();
    for (int r = 0; r < tablaEntrada_->rowCount(); ++r) {
        auto valor = [&](int c) { return tablaEntrada_->item(r, c) ? tablaEntrada_->item(r, c)->data(Qt::EditRole).toInt() : 0; };
        Proceso p;
        QString nom = tablaEntrada_->item(r, 0) ? tablaEntrada_->item(r, 0)->text().trimmed() : QString();
        p.nombre = (nom.isEmpty() ? QString("P%1").arg(r + 1) : nom).toStdString();
        p.tamanio = valor(1);
        p.llegada = valor(2);
        p.rafaga = valor(3);
        p.prioridad = valor(4);
        ps.push_back(p);
    }
    if (ps.empty()) { error = "Agregue al menos un proceso."; return false; }
    return true;
}

// ---------------------------------------------------------------------
// Página 2: Simulación (tablero)
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaSimulacion() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(20);

    // ---- Banda con KPIs ----
    bandaSim_ = new BandaEncabezado("Simulación", "—");
    bandaSim_->setSolape(52);
    auto datoBanda = [&](QLabel*& valor, const QString& etiqueta) {
        auto* c = new QVBoxLayout;
        c->setSpacing(0);
        valor = new QLabel("—");
        valor->setObjectName("datoBanda");
        valor->setAlignment(Qt::AlignRight);
        auto* e = new QLabel(etiqueta);
        e->setObjectName("etiquetaBanda");
        e->setAlignment(Qt::AlignRight);
        c->addWidget(valor);
        c->addWidget(e);
        bandaSim_->derecha()->addLayout(c);
    };
    datoBanda(lbBandaT_, "INSTANTE t");
    datoBanda(lbBandaK_, "HUECOS k");
    datoBanda(lbBandaIFE_, "ÍNDICE FE");

    kpiU_  = new TarjetaKPI("Usado", "U", TarjetaKPI::Forma::Cubo);
    kpiFI_ = new TarjetaKPI("Fragmentación interna", "FI", TarjetaKPI::Forma::Capas);
    kpiFE_ = new TarjetaKPI("Fragmentación externa", "FE", TarjetaKPI::Forma::Diamante);
    kpiL_  = new TarjetaKPI("Libre", "L", TarjetaKPI::Forma::Check);
    for (auto* k : {kpiU_, kpiFI_, kpiFE_, kpiL_}) bandaSim_->filaKPI()->addWidget(k);
    v->addWidget(bandaSim_);

    auto* cuerpo = new QVBoxLayout;
    cuerpo->setContentsMargins(22, 0, 22, 0);
    cuerpo->setSpacing(20);

    // ---- Controles de tiempo ----
    auto* tCtrl = new Tarjeta("Línea de tiempo");
    chipConservacion_ = new QLabel;
    chipConservacion_->setObjectName("chipOk");
    chipFE_ = new QLabel;
    chipFE_->setObjectName("chip");
    tCtrl->cabecera()->addWidget(chipFE_);
    tCtrl->cabecera()->addSpacing(8);
    tCtrl->cabecera()->addWidget(chipConservacion_);

    auto* fila = new QHBoxLayout;
    fila->setSpacing(8);
    auto ctrl = [&](const QString& icono, const QString& tip) {
        auto* b = new QPushButton;
        b->setObjectName("control");
        b->setIcon(Iconos::crear(icono, Tema::texto, 14));
        b->setToolTip(tip);
        b->setCursor(Qt::PointingHandCursor);
        fila->addWidget(b);
        return b;
    };
    auto* bInicio = ctrl("inicio", "Primer instante");
    auto* bAnt = ctrl("anterior", "Instante anterior");
    btnPlay_ = new QPushButton("  Reproducir");
    btnPlay_->setObjectName("primario");
    btnPlay_->setIcon(Iconos::crear("play", Qt::white, 12));
    btnPlay_->setCursor(Qt::PointingHandCursor);
    btnPlay_->setFixedWidth(130);
    fila->addWidget(btnPlay_);
    auto* bSig = ctrl("siguiente", "Instante siguiente");
    auto* bFin = ctrl("fin", "Último instante");
    fila->addSpacing(10);
    chipT_ = new QLabel("t = 0");
    chipT_->setObjectName("chipT");
    chipT_->setMinimumWidth(92);
    chipT_->setAlignment(Qt::AlignCenter);
    fila->addWidget(chipT_);
    slider_ = new QSlider(Qt::Horizontal);
    slider_->setCursor(Qt::PointingHandCursor);
    fila->addWidget(slider_, 1);
    fila->addSpacing(10);
    fila->addWidget(etiquetaCampo("Velocidad"));
    cbVelocidad_ = new QComboBox;
    cbVelocidad_->addItems({"0.5×", "1×", "2×", "4×"});
    cbVelocidad_->setCurrentIndex(1);
    fila->addWidget(cbVelocidad_);
    tCtrl->contenido()->addLayout(fila);
    cuerpo->addWidget(tCtrl);

    connect(slider_, &QSlider::valueChanged, this, &VentanaPrincipal::mostrarInstante);
    connect(bInicio, &QPushButton::clicked, this, [this] { slider_->setValue(0); });
    connect(bAnt, &QPushButton::clicked, this, [this] { slider_->setValue(slider_->value() - 1); });
    connect(bSig, &QPushButton::clicked, this, [this] { slider_->setValue(slider_->value() + 1); });
    connect(bFin, &QPushButton::clicked, this, [this] { slider_->setValue(slider_->maximum()); });
    connect(btnPlay_, &QPushButton::clicked, this, &VentanaPrincipal::alternarReproduccion);
    connect(cbVelocidad_, &QComboBox::currentIndexChanged, this, [this] {
        if (temporizador_->isActive()) alternarReproduccion(), alternarReproduccion();
    });

    // ---- Fila 1: mapa de memoria + dona ----
    auto* f1 = new QHBoxLayout;
    f1->setSpacing(20);
    auto* tMapa = new Tarjeta("Mapa de memoria en el instante t");
    wMemoria_ = new WidgetMemoria;
    tMapa->contenido()->addWidget(wMemoria_);
    f1->addWidget(tMapa, 3);
    auto* tDona = new Tarjeta("Distribución de S");
    wDona_ = new WidgetDona;
    tDona->contenido()->addWidget(wDona_);
    f1->addWidget(tDona, 1);
    cuerpo->addLayout(f1);

    // ---- Fila 2: evolución + bitácora ----
    auto* f2 = new QHBoxLayout;
    f2->setSpacing(20);
    auto* tEvo = new Tarjeta("Evolución de la memoria en el tiempo");
    auto* notaEvo = new QLabel("Clic en el gráfico para saltar a ese instante");
    notaEvo->setObjectName("ayuda");
    tEvo->cabecera()->addWidget(notaEvo);
    wEvolucion_ = new WidgetEvolucion;
    tEvo->contenido()->addWidget(wEvolucion_);
    f2->addWidget(tEvo, 3);
    auto* tBit = new Tarjeta("Bitácora de eventos");
    bitacora_ = new QListWidget;
    bitacora_->setObjectName("bitacora");
    bitacora_->setIconSize(QSize(12, 12));
    bitacora_->setWordWrap(true);
    tBit->contenido()->addWidget(bitacora_);
    tBit->setFixedHeight(330);
    f2->addWidget(tBit, 2);
    cuerpo->addLayout(f2);
    connect(wEvolucion_, &WidgetEvolucion::instanteElegido, slider_, &QSlider::setValue);

    // ---- Fila 3: diagrama de estados ----
    auto* tEst = new Tarjeta("Diagrama de estados de los procesos");
    auto* notaEst = new QLabel("Cada columna es un instante t · clic para saltar");
    notaEst->setObjectName("ayuda");
    tEst->cabecera()->addWidget(notaEst);
    wEstados_ = new WidgetEstados;
    auto* scEst = new QScrollArea;
    scEst->setWidgetResizable(true);
    scEst->setFrameShape(QFrame::NoFrame);
    scEst->setWidget(wEstados_);
    scEst->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scEstados_ = scEst;
    tEst->contenido()->addWidget(scEst);
    cuerpo->addWidget(tEst);
    connect(wEstados_, &WidgetEstados::instanteElegido, slider_, &QSlider::setValue);

    // ---- Fila 4: tabla de procesos en t + colas ----
    auto* f4 = new QHBoxLayout;
    f4->setSpacing(20);
    auto* tTab = new Tarjeta("Procesos en el instante t");
    tablaEstado_ = nuevaTabla({"Proceso", "m (KB)", "Llegada", "Ráfaga", "Restante ρ(t)", "Estado",
                               "Bloque [d, d+s)", "FI del bloque"});
    tablaEstado_->setItemDelegateForColumn(0, new DelegadoProceso(tablaEstado_));
    tablaEstado_->setItemDelegateForColumn(5, new DelegadoEstado(tablaEstado_));
    tablaEstado_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tTab->contenido()->addWidget(tablaEstado_);
    f4->addWidget(tTab, 3);

    auto* tColas = new Tarjeta("Colas del sistema");
    auto colaFila = [&](const QString& titulo, const QString& ayuda, QLabel*& lb) {
        auto* t = new QLabel(titulo);
        t->setObjectName("tituloTarjeta");
        t->setStyleSheet("font-size:13px;");
        auto* a = new QLabel(ayuda);
        a->setObjectName("ayuda");
        lb = new QLabel("—");
        lb->setWordWrap(true);
        lb->setTextFormat(Qt::RichText);
        tColas->contenido()->addWidget(t);
        tColas->contenido()->addWidget(a);
        tColas->contenido()->addWidget(lb);
        tColas->contenido()->addSpacing(8);
    };
    colaFila("CPU", "Proceso en ejecución", lbCPU_);
    colaFila("R(t) · cola de listos", "Cargados en memoria, esperando CPU", lbColaListos_);
    colaFila("Q_mem(t) · cola de memoria", "Llegaron pero C_j = ∅ (no hay hueco)", lbColaMem_);
    tColas->contenido()->addStretch();
    f4->addWidget(tColas, 1);
    cuerpo->addLayout(f4);

    v->addLayout(cuerpo);
    return pagina;
}

// ---------------------------------------------------------------------
// Página 3: Resultados y comparación
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaResultados() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(20);

    bandaRes_ = new BandaEncabezado("Resultados", "Métricas finales por proceso y comparación de políticas");
    bandaRes_->setSolape(52);
    kpiT_   = new TarjetaKPI("Retorno medio", "T̄", TarjetaKPI::Forma::Cubo);
    kpiW_   = new TarjetaKPI("Espera media", "W̄", TarjetaKPI::Forma::Capas);
    kpiFIm_ = new TarjetaKPI("Frag. interna media", "FI", TarjetaKPI::Forma::Diamante);
    kpiFEm_ = new TarjetaKPI("Frag. externa media", "FE", TarjetaKPI::Forma::Check);
    for (auto* k : {kpiT_, kpiW_, kpiFIm_, kpiFEm_}) bandaRes_->filaKPI()->addWidget(k);
    v->addWidget(bandaRes_);

    auto* cuerpo = new QVBoxLayout;
    cuerpo->setContentsMargins(22, 0, 22, 0);
    cuerpo->setSpacing(20);

    auto* tRes = new Tarjeta("Resultados por proceso");
    auto* f = new QLabel("T = f − a   ·   W = T − r   (W incluye la espera por memoria y por CPU)");
    f->setObjectName("ayuda");
    tRes->cabecera()->addWidget(f);
    tablaResultados_ = nuevaTabla({"Proceso", "m (KB)", "Llegada a", "Ráfaga r", "Prioridad π",
                                   "Carga", "1ª CPU", "Fin f", "Retorno T", "Espera W", "Estado"});
    tablaResultados_->setItemDelegateForColumn(0, new DelegadoProceso(tablaResultados_));
    tablaResultados_->setItemDelegateForColumn(10, new DelegadoEstado(tablaResultados_));
    tablaResultados_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaResultados_->horizontalHeader()->setSectionResizeMode(10, QHeaderView::ResizeToContents);
    tRes->contenido()->addWidget(tablaResultados_);
    cuerpo->addWidget(tRes);

    auto* fila = new QHBoxLayout;
    fila->setSpacing(20);
    auto* tComp = new Tarjeta("Comparación de políticas de memoria (misma entrada)");
    auto* notaComp = new QLabel("Promedios sobre todos los instantes t");
    notaComp->setObjectName("ayuda");
    tComp->cabecera()->addWidget(notaComp);
    tablaComparacion_ = nuevaTabla({"Política", "%U", "%FI", "%FE", "%FE máx.",
                                    "t con FE", "T̄", "W̄", "t total"});
    tablaComparacion_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaComparacion_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tComp->contenido()->addWidget(tablaComparacion_);
    lbConclusion_ = new QLabel;
    lbConclusion_->setWordWrap(true);
    lbConclusion_->setTextFormat(Qt::RichText);
    lbConclusion_->setStyleSheet("background:#FDF2F2; border-left:3px solid #F16C69; padding:10px 12px;");
    tComp->contenido()->addWidget(lbConclusion_);
    fila->addWidget(tComp, 3);

    auto* tBar = new Tarjeta("Fragmentación media por política");
    wBarras_ = new WidgetBarras;
    tBar->contenido()->addWidget(wBarras_);
    fila->addWidget(tBar, 2);
    cuerpo->addLayout(fila);

    v->addLayout(cuerpo);
    return pagina;
}

// ---------------------------------------------------------------------
// Página 4: Teoría (apoyo para la exposición)
// ---------------------------------------------------------------------
QWidget* VentanaPrincipal::crearPaginaTeoria() {
    auto* pagina = new QWidget;
    auto* v = new QVBoxLayout(pagina);
    v->setContentsMargins(0, 0, 0, 22);
    v->setSpacing(20);
    auto* banda = new BandaEncabezado("Teoría y fórmulas", "Resumen del formulario para la exposición");
    banda->setFixedHeight(84);
    v->addWidget(banda);

    auto* grid = new QGridLayout;
    grid->setContentsMargins(22, 0, 22, 0);
    grid->setSpacing(20);

    auto tarjeta = [&](int fila, int col, const QString& titulo, const QString& html) {
        auto* t = new Tarjeta(titulo);
        auto* l = new QLabel(html);
        l->setObjectName("formula");
        l->setWordWrap(true);
        l->setTextFormat(Qt::RichText);
        t->contenido()->addWidget(l);
        t->contenido()->addStretch();
        grid->addWidget(t, fila, col);
    };

    tarjeta(0, 0, "Candidatos y políticas de asignación",
        "<p><b>C<sub>j</sub> = { i | h<sub>i</sub> ≥ m<sub>j</sub> }</b> &nbsp;— huecos donde cabe p<sub>j</sub></p>"
        "<p><b>Primer Ajuste:</b> i* = min{ i ∈ C<sub>j</sub> }<br>"
        "<b>Mejor Ajuste:</b> i* = argmin<sub>i∈C<sub>j</sub></sub> (h<sub>i</sub> − m<sub>j</sub>)<br>"
        "<b>Peor Ajuste:</b> i* = argmax<sub>i∈C<sub>j</sub></sub> h<sub>i</sub></p>"
        "<p style='color:#8A94A6'>Si C<sub>j</sub> = ∅ el proceso espera en Q<sub>mem</sub>. "
        "min devuelve un valor; argmin devuelve <i>dónde</i> está.</p>");
    tarjeta(0, 1, "Particiones fijas vs. dinámicas",
        "<p><b>Fijas:</b> S = Σ s<sub>i</sub>. El proceso ocupa la partición completa.<br>"
        "FI = Σ<sub>ocupadas</sub> (s<sub>i</sub> − m<sub>j(i)</sub>)</p>"
        "<p><b>Dinámicas:</b> s<sub>i</sub> = m<sub>j(i)</sub> ⇒ FI = 0.<br>"
        "<b>División:</b> [d, d+h) → [d, d+m) ∪ [d+m, d+h)<br>"
        "<b>Fusión:</b> si d<sub>a</sub> + h<sub>a</sub> = d<sub>b</sub> ⇒ [d<sub>a</sub>, d<sub>a</sub> + h<sub>a</sub> + h<sub>b</sub>)</p>");
    tarjeta(1, 0, "Fragmentación externa",
        "<p>FE para p<sub>j</sub> ⇔ <b>C<sub>j</sub> = ∅ ∧ L(t) ≥ m<sub>j</sub></b></p>"
        "<p>FE(t) = L(t) si algún proceso de Q<sub>mem</sub> cumple la condición; si no, 0.</p>"
        "<p>Índice: IFE(t) = 1 − max h<sub>i</sub> / L(t) &nbsp;(0 = todo junto, →1 = disperso)</p>"
        "<p style='color:#8A94A6'>Ocurre en fijas y en dinámicas (efecto tablero de ajedrez).</p>");
    tarjeta(1, 1, "Indicadores y verificación",
        "<p><b>S = U(t) + FI(t) + L(t)</b> &nbsp;— si no se cumple, hay un error.</p>"
        "<p>%X(t) = X(t) / S · 100 &nbsp;para X ∈ {U, FI, L, FE}<br>"
        "%U + %FI + %L = 100 %</p>"
        "<p style='color:#8A94A6'>FE no se suma aparte: es una parte de L que no se puede usar.</p>");
    tarjeta(2, 0, "Planificación de CPU",
        "<p>FCFS: argmin a<sub>j</sub> · SJF: argmin r<sub>j</sub> · SRTF: argmin ρ<sub>j</sub>(t)<br>"
        "Prioridad: argmin π<sub>j</sub> · Round Robin: turno con quantum q</p>"
        "<p>T<sub>j</sub> = f<sub>j</sub> − a<sub>j</sub> &nbsp;·&nbsp; W<sub>j</sub> = T<sub>j</sub> − r<sub>j</sub></p>");
    tarjeta(2, 1, "Ciclo en cada instante t",
        "<ol><li>Llegadas (a<sub>j</sub> = t) → Q<sub>mem</sub></li>"
        "<li>Asignación de memoria con la política elegida</li>"
        "<li>Planificación de CPU sobre R(t)</li>"
        "<li>Métricas e instantánea (se grafica)</li>"
        "<li>Ejecutar 1 unidad; si ρ<sub>j</sub> = 0, liberar y fusionar</li></ol>");
    v->addLayout(grid);
    v->addStretch();
    return pagina;
}

// =====================================================================
//                          SIMULACIÓN
// =====================================================================
void VentanaPrincipal::simular() {
    detenerReproduccion();
    ConfigSimulacion cfg;
    std::vector<Proceso> ps;
    QString error;
    if (!leerEntrada(cfg, ps, error)) {
        QMessageBox::warning(this, "Datos incompletos", error);
        irAPagina(PagConfig);
        return;
    }
    std::string err;
    if (!sim_.ejecutar(cfg, ps, &err)) {
        QMessageBox::warning(this, "No se pudo simular", QString::fromStdString(err));
        irAPagina(PagConfig);
        return;
    }
    // Misma entrada con las tres políticas, para la comparación
    for (int k = 0; k < 3; ++k) {
        ConfigSimulacion c = cfg;
        c.politicaMemoria = static_cast<Politica>(k);
        comparacion_[k].ejecutar(c, ps);
    }
    haySimulacion_ = true;

    QString resumen = QString("%1 · %2 · %3%4 · S = %5 KB")
        .arg(cfg.tipo == TipoParticion::Fija ? "Particiones fijas" : "Particiones dinámicas")
        .arg(QString::fromStdString(nombrePolitica(cfg.politicaMemoria)))
        .arg(QString::fromStdString(nombrePoliticaCPU(cfg.politicaCPU)))
        .arg(cfg.politicaCPU == PoliticaCPU::RoundRobin ? QString(" (q = %1)").arg(cfg.quantum) : QString())
        .arg(sim_.instantes().front().S);
    bandaSim_->setSubtitulo(resumen);
    bandaRes_->setSubtitulo(resumen);

    wEvolucion_->setDatos(&sim_.instantes());
    wEstados_->setDatos(&sim_.instantes(), &sim_.procesos());
    scEstados_->setFixedHeight(wEstados_->minimumHeight() + 14);

    tablaEstado_->setRowCount((int)sim_.procesos().size());
    ajustarAlto(tablaEstado_);

    slider_->blockSignals(true);
    slider_->setRange(0, (int)sim_.instantes().size() - 1);
    slider_->setValue(0);
    slider_->blockSignals(false);
    mostrarInstante(0);
    actualizarResultados();
    irAPagina(PagSimulacion);
}

void VentanaPrincipal::mostrarInstante(int t) {
    if (!haySimulacion_ || t < 0 || t >= (int)sim_.instantes().size()) return;
    const Instantanea& s = sim_.instantes()[t];
    const auto& ps = sim_.procesos();
    const int ultimo = (int)sim_.instantes().size() - 1;

    // Banda y KPIs
    lbBandaT_->setText(QString("%1 / %2").arg(t).arg(ultimo));
    lbBandaK_->setText(QString::number(s.huecos));
    lbBandaIFE_->setText(QString::number(s.IFE, 'f', 2));
    kpiU_->setValor(QString("%1 KB").arg(s.U), porcentaje(s.pct(s.U)), QString("de S = %1 KB").arg(s.S));
    kpiFI_->setValor(QString("%1 KB").arg(s.FI), porcentaje(s.pct(s.FI)), "Σ (s − m) dentro de bloques");
    kpiFE_->setValor(QString("%1 KB").arg(s.FE), porcentaje(s.pct(s.FE)),
                     s.FE > 0 ? "L ≥ m, pero C = ∅" : "nadie bloqueado por huecos");
    kpiL_->setValor(QString("%1 KB").arg(s.L), porcentaje(s.pct(s.L)),
                    QString("k = %1 · máx. hueco %2").arg(s.huecos).arg(s.mayorHueco));

    // Chips
    chipT_->setText(QString("t = %1").arg(t));
    chipConservacion_->setObjectName(s.conservacionOK ? "chipOk" : "chipMal");
    chipConservacion_->setText(QString("S = U + FI + L  →  %1 = %2 + %3 + %4  %5")
                                   .arg(s.S).arg(s.U).arg(s.FI).arg(s.L).arg(s.conservacionOK ? "✓" : "✗"));
    chipConservacion_->style()->unpolish(chipConservacion_);
    chipConservacion_->style()->polish(chipConservacion_);
    chipFE_->setText(QString("IFE = 1 − %1 / %2 = %3").arg(s.mayorHueco).arg(s.L).arg(s.IFE, 0, 'f', 2));
    if (s.L == 0) chipFE_->setText("IFE = 0 (no hay memoria libre)");

    // Gráficos
    wMemoria_->mostrar(&s, &ps, sim_.config().tipo);
    wDona_->mostrar(&s);
    wEvolucion_->setInstante(t);
    wEstados_->setInstante(t);

    // Tabla de procesos en t
    for (int j = 0; j < (int)ps.size(); ++j) {
        const Proceso& p = ps[j];
        auto* nom = celda(QString::fromStdString(p.nombre), false);
        nom->setData(DelegadoProceso::RolPid, j + 1);
        tablaEstado_->setItem(j, 0, nom);
        tablaEstado_->setItem(j, 1, celda(QString::number(p.tamanio)));
        tablaEstado_->setItem(j, 2, celda(QString::number(p.llegada)));
        tablaEstado_->setItem(j, 3, celda(QString::number(p.rafaga)));
        tablaEstado_->setItem(j, 4, celda(QString::number(s.restantes[j])));
        auto* est = celda("", false);
        est->setData(DelegadoEstado::RolEstado, static_cast<int>(s.estados[j]));
        tablaEstado_->setItem(j, 5, est);
        QString bloque = "—", fi = "—";
        for (const Bloque& b : s.bloques) {
            if (b.pid == p.pid) {
                bloque = QString("[%1, %2)").arg(b.inicio).arg(b.fin());
                fi = QString("%1 KB").arg(b.fragInterna());
            }
        }
        tablaEstado_->setItem(j, 6, celda(bloque));
        tablaEstado_->setItem(j, 7, celda(fi));
    }

    // Colas
    auto chips = [&](const std::vector<int>& idxs) {
        if (idxs.empty()) return QString("<span style='color:#A3ACBA'>vacía</span>");
        QString html;
        for (int idx : idxs) {
            html += QString("<span style='background:%1; color:white; font-weight:bold;'>&nbsp;%2&nbsp;</span>&nbsp; ")
                        .arg(Tema::colorProceso(idx + 1).name()).arg(nombreDe(ps, idx));
        }
        return html;
    };
    lbCPU_->setText(s.enCPU >= 0 ? chips({s.enCPU}) : QString("<span style='color:#A3ACBA'>ociosa</span>"));
    lbColaListos_->setText(chips(s.colaListos));
    lbColaMem_->setText(chips(s.colaMemoria));

    // Bitácora: eventos hasta t (instantes más recientes arriba; dentro de un mismo t, en orden)
    bitacora_->clear();
    std::vector<const Evento*> visibles;
    for (const Evento& e : sim_.eventos())
        if (e.t <= t) visibles.push_back(&e);
    std::stable_sort(visibles.begin(), visibles.end(),
                     [](const Evento* a, const Evento* b) { return a->t > b->t; });
    for (const Evento* it : visibles) {
        QColor c;
        switch (it->tipo) {
        case TipoEvento::Llegada:    c = Tema::textoSuave; break;
        case TipoEvento::Asignacion: c = Tema::cian; break;
        case TipoEvento::Espera:     c = Tema::ambar; break;
        case TipoEvento::CPU:        c = Tema::verde; break;
        case TipoEvento::Fin:        c = Tema::coral; break;
        case TipoEvento::Rechazo:    c = Tema::rojo; break;
        }
        auto* item = new QListWidgetItem(Iconos::punto(c),
                                         QString("t = %1   %2").arg(it->t).arg(QString::fromStdString(it->texto)));
        if (it->t == t) {
            QFont f = item->font(); f.setBold(true);
            item->setFont(f);
        } else {
            item->setForeground(Tema::textoSuave);
        }
        bitacora_->addItem(item);
    }
}

void VentanaPrincipal::alternarReproduccion() {
    if (temporizador_->isActive()) { detenerReproduccion(); return; }
    if (slider_->value() >= slider_->maximum()) slider_->setValue(0);
    const int ms[] = {1400, 700, 350, 175};
    temporizador_->start(ms[cbVelocidad_->currentIndex()]);
    btnPlay_->setText("  Pausa");
    btnPlay_->setIcon(Iconos::crear("pausa", Qt::white, 12));
}

void VentanaPrincipal::detenerReproduccion() {
    if (!temporizador_) return;
    temporizador_->stop();
    btnPlay_->setText("  Reproducir");
    btnPlay_->setIcon(Iconos::crear("play", Qt::white, 12));
}

void VentanaPrincipal::avanzarAutomatico() {
    if (slider_->value() >= slider_->maximum()) { detenerReproduccion(); return; }
    slider_->setValue(slider_->value() + 1);
}

// =====================================================================
//                         RESULTADOS
// =====================================================================
void VentanaPrincipal::actualizarResultados() {
    const auto& ps = sim_.procesos();
    const Resumen r = sim_.resumen();

    kpiT_->setValor(QString::number(r.retornoMedio, 'f', 2), QString("%1 terminados").arg(r.terminados), "unidades de tiempo");
    kpiW_->setValor(QString::number(r.esperaMedia, 'f', 2), QString("%1 rechazados").arg(r.rechazados), "memoria + CPU");
    kpiFIm_->setValor(porcentaje(r.fiMedio), "promedio", "de S en todos los t");
    kpiFEm_->setValor(porcentaje(r.feMedio), QString("%1 instantes").arg(r.instantesConFE), "con FE > 0");

    // Tabla por proceso
    tablaResultados_->setRowCount((int)ps.size() + 1);
    auto t = [](int v) { return v < 0 ? QString("—") : QString::number(v); };
    for (int j = 0; j < (int)ps.size(); ++j) {
        const Proceso& p = ps[j];
        bool fin = p.estado == Estado::Terminado;
        auto* nom = celda(QString::fromStdString(p.nombre), false);
        nom->setData(DelegadoProceso::RolPid, j + 1);
        tablaResultados_->setItem(j, 0, nom);
        tablaResultados_->setItem(j, 1, celda(QString::number(p.tamanio)));
        tablaResultados_->setItem(j, 2, celda(QString::number(p.llegada)));
        tablaResultados_->setItem(j, 3, celda(QString::number(p.rafaga)));
        tablaResultados_->setItem(j, 4, celda(QString::number(p.prioridad)));
        tablaResultados_->setItem(j, 5, celda(t(p.tCarga)));
        tablaResultados_->setItem(j, 6, celda(t(p.tPrimeraCPU)));
        tablaResultados_->setItem(j, 7, celda(t(p.tFin)));
        tablaResultados_->setItem(j, 8, celda(fin ? QString::number(p.retorno()) : "—"));
        tablaResultados_->setItem(j, 9, celda(fin ? QString::number(p.espera()) : "—"));
        auto* est = celda("", false);
        est->setData(DelegadoEstado::RolEstado, static_cast<int>(p.estado));
        tablaResultados_->setItem(j, 10, est);
    }
    int ult = (int)ps.size();
    tablaResultados_->setItem(ult, 0, celda("Promedio"));
    for (int c = 1; c <= 7; ++c) tablaResultados_->setItem(ult, c, celda(""));
    tablaResultados_->setItem(ult, 8, celda(QString::number(r.retornoMedio, 'f', 2)));
    tablaResultados_->setItem(ult, 9, celda(QString::number(r.esperaMedia, 'f', 2)));
    tablaResultados_->setItem(ult, 10, celda(""));
    for (int c = 0; c < tablaResultados_->columnCount(); ++c) {
        QFont f = tablaResultados_->item(ult, c)->font(); f.setBold(true);
        tablaResultados_->item(ult, c)->setFont(f);
        tablaResultados_->item(ult, c)->setBackground(QColor(0xF7, 0xF8, 0xFB));
    }
    ajustarAlto(tablaResultados_);

    // Comparación de las 3 políticas
    Resumen rc[3];
    for (int k = 0; k < 3; ++k) rc[k] = comparacion_[k].resumen();
    tablaComparacion_->setRowCount(3);
    // Resalta en verde el mejor valor de la columna (todos, si hay empate).
    // Devuelve el índice ganador, o -1 si las tres políticas empatan.
    auto marcarMejor = [&](int col, auto valor, bool menorEsMejor) {
        int mejor = 0;
        for (int k = 1; k < 3; ++k)
            if (menorEsMejor ? valor(rc[k]) < valor(rc[mejor]) : valor(rc[k]) > valor(rc[mejor])) mejor = k;
        int empates = 0;
        for (int k = 0; k < 3; ++k) {
            if (std::abs(valor(rc[k]) - valor(rc[mejor])) > 1e-9) continue;
            ++empates;
            auto* it = tablaComparacion_->item(k, col);
            QFont f = it->font(); f.setBold(true);
            it->setFont(f);
            it->setForeground(QColor(0x01, 0x98, 0x6D));
        }
        return empates == 3 ? -1 : mejor;
    };
    for (int k = 0; k < 3; ++k) {
        const Resumen& x = rc[k];
        auto* nom = celda(QString::fromStdString(nombrePolitica(static_cast<Politica>(k))));
        if (k == static_cast<int>(sim_.config().politicaMemoria)) {
            nom->setText(nom->text() + "  (actual)");
            QFont f = nom->font(); f.setBold(true); nom->setFont(f);
        }
        tablaComparacion_->setItem(k, 0, nom);
        tablaComparacion_->setItem(k, 1, celda(porcentaje(x.usadoMedio)));
        tablaComparacion_->setItem(k, 2, celda(porcentaje(x.fiMedio)));
        tablaComparacion_->setItem(k, 3, celda(porcentaje(x.feMedio)));
        tablaComparacion_->setItem(k, 4, celda(porcentaje(x.feMaximo)));
        tablaComparacion_->setItem(k, 5, celda(QString::number(x.instantesConFE)));
        tablaComparacion_->setItem(k, 6, celda(QString::number(x.retornoMedio, 'f', 2)));
        tablaComparacion_->setItem(k, 7, celda(QString::number(x.esperaMedia, 'f', 2)));
        tablaComparacion_->setItem(k, 8, celda(QString::number(x.tiempoTotal)));
    }
    marcarMejor(1, [](const Resumen& x) { return x.usadoMedio; }, false);
    marcarMejor(2, [](const Resumen& x) { return x.fiMedio; }, true);
    int mejorFE = marcarMejor(3, [](const Resumen& x) { return x.feMedio; }, true);
    marcarMejor(4, [](const Resumen& x) { return x.feMaximo; }, true);
    marcarMejor(5, [](const Resumen& x) { return (double)x.instantesConFE; }, true);
    marcarMejor(6, [](const Resumen& x) { return x.retornoMedio; }, true);
    int mejorW = marcarMejor(7, [](const Resumen& x) { return x.esperaMedia; }, true);
    marcarMejor(8, [](const Resumen& x) { return (double)x.tiempoTotal; }, true);
    ajustarAlto(tablaComparacion_);

    auto nomPol = [](int k) { return QString::fromStdString(nombrePolitica(static_cast<Politica>(k))); };
    QString fe = mejorFE < 0
        ? QString("las tres políticas tuvieron la misma fragmentación externa media (%1)").arg(porcentaje(rc[0].feMedio))
        : QString("<b>%1</b> tuvo la menor fragmentación externa media (%2)")
              .arg(nomPol(mejorFE)).arg(porcentaje(rc[mejorFE].feMedio));
    QString w = mejorW < 0
        ? QString("la espera media fue igual en las tres (%1)").arg(QString::number(rc[0].esperaMedia, 'f', 2))
        : QString("<b>%1</b> logró la menor espera media (%2)")
              .arg(nomPol(mejorW)).arg(QString::number(rc[mejorW].esperaMedia, 'f', 2));
    lbConclusion_->setText(QString("<b>Lectura:</b> con esta entrada, %1, y %2. En verde, el mejor valor de "
                                   "cada columna. La conclusión depende de los datos: pruebe otras cargas.")
                               .arg(fe, w));

    std::vector<WidgetBarras::Serie> series = {
        {"% Frag. interna", Tema::coral, {rc[0].fiMedio, rc[1].fiMedio, rc[2].fiMedio}},
        {"% Frag. externa", Tema::ambar, {rc[0].feMedio, rc[1].feMedio, rc[2].feMedio}},
        {"% Usado", Tema::cian, {rc[0].usadoMedio, rc[1].usadoMedio, rc[2].usadoMedio}},
    };
    wBarras_->setDatos({"Primer", "Mejor", "Peor"}, series, "%");
}
