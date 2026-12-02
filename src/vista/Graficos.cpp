#include "Graficos.h"
#include "Tema.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <algorithm>
#include <cmath>

static QString kb(int v) { return QString("%1 KB").arg(v); }

static void dibujarLeyenda(QPainter& p, qreal x, qreal y, const QColor& c, const QString& texto,
                           bool rayado = false, bool punteado = false) {
    QRectF cuadro(x, y - 6, 12, 12);
    p.setPen(punteado ? QPen(c.darker(130), 1, Qt::DashLine) : Qt::NoPen);
    p.setBrush(c);
    if (rayado) p.setBrush(QBrush(Tema::coral, Qt::BDiagPattern));
    p.drawRoundedRect(cuadro, 2, 2);
    p.setPen(Tema::textoSuave);
    p.drawText(QPointF(x + 18, y + 4), texto);
}

// =====================================================================
//                          MAPA DE MEMORIA
// =====================================================================
WidgetMemoria::WidgetMemoria(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(205);
    setMouseTracking(true);
}

void WidgetMemoria::mostrar(const Instantanea* s, const std::vector<Proceso>* ps, TipoParticion tipo) {
    s_ = s; ps_ = ps; tipo_ = tipo;
    update();
}

QRectF WidgetMemoria::areaBarra() const { return QRectF(10, 34, width() - 20, 86); }

// Escala horizontal: x = izquierda + (d_i / S) · ancho
QRectF WidgetMemoria::rectBloque(const Bloque& b) const {
    QRectF a = areaBarra();
    qreal x0 = a.left() + a.width() * b.inicio / s_->S;
    qreal x1 = a.left() + a.width() * b.fin() / s_->S;
    return QRectF(x0, a.top(), x1 - x0, a.height());
}

void WidgetMemoria::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!s_ || s_->S <= 0) {
        p.setPen(Tema::textoSuave);
        p.drawText(rect(), Qt::AlignCenter, "Ejecute una simulación para ver la memoria");
        return;
    }
    const QRectF a = areaBarra();
    QFont base = font();

    // Fondo de la barra
    p.setPen(Qt::NoPen);
    p.setBrush(Tema::libre);
    p.drawRoundedRect(a, 4, 4);

    for (const Bloque& b : s_->bloques) {
        QRectF r = rectBloque(b);
        if (b.estaLibre()) {
            // Hueco libre: punteado; ámbar si en este instante hay fragmentación externa
            bool fe = s_->FE > 0;
            p.setBrush(fe ? QColor(0xFF, 0xF6, 0xE6) : Tema::libre);
            p.setPen(QPen(fe ? Tema::ambar : QColor(0xC3, 0xCA, 0xD5), 1.4, Qt::DashLine));
            p.drawRect(r.adjusted(1, 1, -1, -1));
            if (r.width() > 34) {
                QFont f = base; f.setPointSizeF(8);
                p.setFont(f);
                p.setPen(fe ? Tema::ambar.darker(125) : Tema::textoSuave);
                p.drawText(r, Qt::AlignCenter, QString(fe ? "Libre (FE)\n%1" : "Libre\n%1").arg(kb(b.tamanio)));
            }
            continue;
        }
        // Parte usada por el proceso: m_j
        QColor c = Tema::colorProceso(b.pid);
        qreal wUsado = r.width() * b.tamUsado / b.tamanio;
        QRectF ru(r.left(), r.top(), wUsado, r.height());
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawRect(ru);

        // Fragmentación interna: s_i - m_j (rayado coral)
        if (b.fragInterna() > 0) {
            QRectF rf(ru.right(), r.top(), r.width() - wUsado, r.height());
            p.setBrush(Tema::coralSuave);
            p.drawRect(rf);
            p.setBrush(QBrush(Tema::coral, Qt::BDiagPattern));
            p.drawRect(rf);
            if (rf.width() > 30) {
                QFont f = base; f.setPointSizeF(7.5); f.setBold(true);
                p.setFont(f);
                p.setPen(Tema::coralOscuro);
                QRectF et(rf.left(), rf.bottom() - 18, rf.width(), 16);
                p.drawText(et, Qt::AlignCenter, QString("FI %1").arg(b.fragInterna()));
            }
        }

        // Nombre del proceso y tamaño
        int idx = b.pid - 1;
        QString nombre = (ps_ && idx >= 0 && idx < (int)ps_->size())
                             ? QString::fromStdString((*ps_)[idx].nombre) : QString("P%1").arg(b.pid);
        if (ru.width() > 26) {
            QFont f = base; f.setBold(true); f.setPointSizeF(ru.width() > 50 ? 10 : 8);
            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(ru.adjusted(0, -10, 0, -10), Qt::AlignCenter, nombre);
            QFont f2 = base; f2.setPointSizeF(7.5);
            p.setFont(f2);
            p.drawText(ru.adjusted(0, 14, 0, 14), Qt::AlignCenter, kb(b.tamUsado));
        }

        // Marca de CPU sobre el bloque del proceso en ejecución
        if (s_->enCPU == idx) {
            QRectF chip(r.left() + 4, a.top() - 24, 46, 18);
            p.setPen(Qt::NoPen);
            p.setBrush(Tema::verde);
            p.drawRoundedRect(chip, 9, 9);
            QFont f = base; f.setPointSizeF(7.5); f.setBold(true);
            p.setFont(f);
            p.setPen(Qt::white);
            p.drawText(chip, Qt::AlignCenter, "CPU");
            p.setPen(QPen(Tema::verde, 2.5));
            p.setBrush(Qt::NoBrush);
            p.drawRect(r.adjusted(1.2, 1.2, -1.2, -1.2));
        }
    }

    // Separadores entre bloques: gruesos en fijas (límites de partición)
    for (const Bloque& b : s_->bloques) {
        QRectF r = rectBloque(b);
        p.setPen(QPen(tipo_ == TipoParticion::Fija ? Tema::oscuro : Qt::white,
                      tipo_ == TipoParticion::Fija ? 2.2 : 1.5));
        if (b.inicio > 0) p.drawLine(QPointF(r.left(), a.top()), QPointF(r.left(), a.bottom()));
    }
    p.setPen(QPen(Tema::borde, 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(a, 4, 4);

    // Eje de direcciones (d_i) bajo la barra
    QFont fe = base; fe.setPointSizeF(7.5);
    p.setFont(fe);
    QFontMetrics fm(fe);
    qreal ultimoX = -1000;
    auto marca = [&](int dir) {
        qreal x = a.left() + a.width() * dir / s_->S;
        p.setPen(QPen(Tema::textoSuave, 1));
        p.drawLine(QPointF(x, a.bottom() + 2), QPointF(x, a.bottom() + 7));
        QString t = QString::number(dir);
        qreal w = fm.horizontalAdvance(t);
        qreal tx = std::clamp(x - w / 2, a.left(), a.right() - w);
        if (tx - ultimoX > 6) {
            p.drawText(QPointF(tx, a.bottom() + 19), t);
            ultimoX = tx + w;
        }
    };
    for (const Bloque& b : s_->bloques) marca(b.inicio);
    marca(s_->S);

    // Leyenda
    QFont fl = base; fl.setPointSizeF(8.5);
    p.setFont(fl);
    qreal y = height() - 14, x = 12;
    dibujarLeyenda(p, x, y, Tema::cian, "Usado por el proceso (m)");                 x += 190;
    dibujarLeyenda(p, x, y, Tema::coralSuave, "Fragmentación interna (s − m)", true);  x += 215;
    dibujarLeyenda(p, x, y, Tema::libre, "Libre", false, true);                      x += 70;
    dibujarLeyenda(p, x, y, QColor(0xFF, 0xF6, 0xE6), "Libre inutilizable (FE)", false, true);
    if (tipo_ == TipoParticion::Fija) {
        x += 180;
        p.setPen(QPen(Tema::oscuro, 2.2));
        p.drawLine(QPointF(x + 6, y - 7), QPointF(x + 6, y + 7));
        p.setPen(Tema::textoSuave);
        p.drawText(QPointF(x + 18, y + 4), "Límite de partición");
    }
}

void WidgetMemoria::mouseMoveEvent(QMouseEvent* e) {
    if (!s_) return;
    QPointF pos = e->position();
    for (const Bloque& b : s_->bloques) {
        if (!rectBloque(b).contains(pos)) continue;
        QString txt;
        if (b.estaLibre()) {
            txt = QString("<b>Hueco libre</b><br>Dirección: [%1, %2)<br>Tamaño h = %3 KB")
                      .arg(b.inicio).arg(b.fin()).arg(b.tamanio);
        } else {
            int idx = b.pid - 1;
            QString nom = ps_ ? QString::fromStdString((*ps_)[idx].nombre) : QString::number(b.pid);
            txt = QString("<b>%1</b><br>Dirección: [%2, %3)<br>Bloque s = %4 KB<br>Proceso m = %5 KB"
                          "<br>Frag. interna = %6 KB")
                      .arg(nom).arg(b.inicio).arg(b.fin()).arg(b.tamanio).arg(b.tamUsado).arg(b.fragInterna());
        }
        QToolTip::showText(e->globalPosition().toPoint(), txt, this);
        return;
    }
    QToolTip::hideText();
}

// =====================================================================
//                               DONA
// =====================================================================
WidgetDona::WidgetDona(QWidget* parent) : QWidget(parent) { setMinimumSize(220, 205); }

void WidgetDona::mostrar(const Instantanea* s) { s_ = s; update(); }

void WidgetDona::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!s_ || s_->S <= 0) return;

    const qreal lado = std::min<qreal>(width() - 20, height() - 58);
    QRectF r((width() - lado) / 2, 4, lado, lado);
    const qreal grosor = lado * 0.13;
    QRectF anillo = r.adjusted(grosor / 2, grosor / 2, -grosor / 2, -grosor / 2);

    struct Parte { int valor; QColor color; };
    Parte partes[] = { {s_->U, Tema::cian}, {s_->FI, Tema::coral}, {s_->L, QColor(0xE6, 0xE9, 0xF0)} };

    // Fondo del anillo
    p.setPen(QPen(QColor(0xF1, 0xF3, 0xF7), grosor, Qt::SolidLine, Qt::FlatCap));
    p.drawArc(anillo, 0, 360 * 16);

    qreal inicio = 90.0;
    for (const Parte& parte : partes) {
        if (parte.valor <= 0) continue;
        qreal ang = 360.0 * parte.valor / s_->S;
        p.setPen(QPen(parte.color, grosor, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(anillo, int(inicio * 16), int(-ang * 16));
        inicio -= ang;
    }

    // Texto central
    QFont f = font(); f.setPointSizeF(lado > 160 ? 17 : 14); f.setWeight(QFont::Medium);
    p.setFont(f);
    p.setPen(Tema::texto);
    p.drawText(r.adjusted(0, -12, 0, -12), Qt::AlignCenter, QString::number(s_->pct(s_->U), 'f', 1) + "%");
    QFont f2 = font(); f2.setPointSizeF(8.5);
    p.setFont(f2);
    p.setPen(Tema::textoSuave);
    p.drawText(r.adjusted(0, 22, 0, 22), Qt::AlignCenter, "memoria usada");

    // Leyenda inferior
    QFont fl = font(); fl.setPointSizeF(8.5);
    p.setFont(fl);
    const QString et[] = {"Usado", "Frag. int.", "Libre"};
    const int vals[] = {s_->U, s_->FI, s_->L};
    qreal ancho = width() / 3.0;
    for (int i = 0; i < 3; ++i) {
        qreal cx = ancho * i + ancho / 2;
        p.setPen(Qt::NoPen);
        p.setBrush(partes[i].color);
        p.drawEllipse(QPointF(cx - 28, height() - 36), 4, 4);
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(cx - 22, height() - 44, 70, 16), Qt::AlignLeft | Qt::AlignVCenter, et[i]);
        p.setPen(Tema::texto);
        QFont fb = fl; fb.setBold(true);
        p.setFont(fb);
        p.drawText(QRectF(cx - 40, height() - 26, 80, 16), Qt::AlignCenter,
                   QString("%1 (%2%)").arg(vals[i]).arg(s_->pct(vals[i]), 0, 'f', 1));
        p.setFont(fl);
    }
}

// =====================================================================
//                         EVOLUCIÓN EN EL TIEMPO
// =====================================================================
WidgetEvolucion::WidgetEvolucion(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(250);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
}

void WidgetEvolucion::setDatos(const std::vector<Instantanea>* d) { datos_ = d; update(); }
void WidgetEvolucion::setInstante(int t) { t_ = t; update(); }

QRectF WidgetEvolucion::areaGrafico() const { return QRectF(44, 48, width() - 60, height() - 80); }

int WidgetEvolucion::instanteEnX(qreal x) const {
    if (!datos_ || datos_->size() < 2) return 0;
    QRectF a = areaGrafico();
    int n = (int)datos_->size() - 1;
    int t = (int)std::lround((x - a.left()) / a.width() * n);
    return std::clamp(t, 0, n);
}

void WidgetEvolucion::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!datos_ || datos_->empty()) return;

    const QRectF a = areaGrafico();
    const int n = std::max<int>(1, (int)datos_->size() - 1);
    auto X = [&](int t) { return a.left() + a.width() * t / n; };
    auto Y = [&](double pct) { return a.bottom() - a.height() * pct / 100.0; };

    // Cuadrícula y eje Y (0..100 %)
    QFont f = font(); f.setPointSizeF(8);
    p.setFont(f);
    for (int k = 0; k <= 4; ++k) {
        double v = 25.0 * k;
        p.setPen(QPen(QColor(0xEE, 0xF1, 0xF5), 1));
        p.drawLine(QPointF(a.left(), Y(v)), QPointF(a.right(), Y(v)));
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(0, Y(v) - 8, 38, 16), Qt::AlignRight | Qt::AlignVCenter, QString("%1%").arg(v));
    }
    // Eje X (t)
    int paso = std::max(1, n / 14);
    for (int t = 0; t <= n; t += paso) {
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(X(t) - 15, a.bottom() + 6, 30, 14), Qt::AlignCenter, QString::number(t));
    }
    p.drawText(QRectF(a.right() - 60, a.bottom() + 18, 60, 14), Qt::AlignRight, "tiempo t");

    // Series: área + línea
    struct Serie { QColor color; QString nombre; int campo; };
    const Serie series[] = { {Tema::cian, "% Usado", 0}, {Tema::coral, "% Frag. interna", 1},
                             {Tema::ambar, "% Frag. externa", 2} };
    for (const Serie& se : series) {
        QPainterPath linea, area;
        for (int t = 0; t <= n && t < (int)datos_->size(); ++t) {
            const Instantanea& s = (*datos_)[t];
            double v = se.campo == 0 ? s.pct(s.U) : se.campo == 1 ? s.pct(s.FI) : s.pct(s.FE);
            QPointF pt(X(t), Y(v));
            if (t == 0) { linea.moveTo(pt); area.moveTo(X(0), a.bottom()); }
            linea.lineTo(pt);
            area.lineTo(pt);
        }
        area.lineTo(X(n), a.bottom());
        area.closeSubpath();
        QColor relleno = se.color; relleno.setAlpha(55);
        p.setPen(Qt::NoPen);
        p.setBrush(relleno);
        p.drawPath(area);
        p.setPen(QPen(se.color, 2));
        p.setBrush(Qt::NoBrush);
        p.drawPath(linea);
    }

    // Marcador del instante actual
    if (t_ >= 0 && t_ < (int)datos_->size()) {
        qreal x = X(t_);
        p.setPen(QPen(Tema::oscuro, 1.2, Qt::DashLine));
        p.drawLine(QPointF(x, a.top()), QPointF(x, a.bottom()));
        const Instantanea& s = (*datos_)[t_];
        double vals[] = {s.pct(s.U), s.pct(s.FI), s.pct(s.FE)};
        for (int i = 0; i < 3; ++i) {
            p.setPen(QPen(Qt::white, 2));
            p.setBrush(series[i].color);
            p.drawEllipse(QPointF(x, Y(vals[i])), 4.5, 4.5);
        }
        QRectF chip(std::min(x - 20, a.right() - 40), a.top() - 22, 40, 18);
        p.setPen(Qt::NoPen);
        p.setBrush(Tema::oscuro);
        p.drawRoundedRect(chip, 9, 9);
        p.setPen(Qt::white);
        QFont fb = f; fb.setBold(true);
        p.setFont(fb);
        p.drawText(chip, Qt::AlignCenter, QString("t=%1").arg(t_));
        p.setFont(f);
    }

    // Leyenda
    qreal lx = a.left();
    for (const Serie& se : series) {
        p.setPen(Qt::NoPen);
        p.setBrush(se.color);
        p.drawRoundedRect(QRectF(lx, 6, 12, 12), 2, 2);
        p.setPen(Tema::textoSuave);
        p.drawText(QPointF(lx + 17, 16), se.nombre);
        lx += 135;
    }
}

void WidgetEvolucion::mousePressEvent(QMouseEvent* e) {
    if (datos_ && !datos_->empty()) emit instanteElegido(instanteEnX(e->position().x()));
}

void WidgetEvolucion::mouseMoveEvent(QMouseEvent* e) {
    if (!datos_ || datos_->empty() || !areaGrafico().contains(e->position())) { QToolTip::hideText(); return; }
    const Instantanea& s = (*datos_)[instanteEnX(e->position().x())];
    QToolTip::showText(e->globalPosition().toPoint(),
        QString("<b>t = %1</b><br>Usado: %2%<br>Frag. interna: %3%<br>Frag. externa: %4%")
            .arg(s.t).arg(s.pct(s.U), 0, 'f', 1).arg(s.pct(s.FI), 0, 'f', 1).arg(s.pct(s.FE), 0, 'f', 1), this);
}

// =====================================================================
//                       DIAGRAMA DE ESTADOS (GANTT)
// =====================================================================
WidgetEstados::WidgetEstados(QWidget* parent) : QWidget(parent) {
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(120);
}

void WidgetEstados::setDatos(const std::vector<Instantanea>* d, const std::vector<Proceso>* ps) {
    datos_ = d; ps_ = ps;
    int filas = ps ? (int)ps->size() : 0;
    int n = d ? (int)d->size() : 0;
    setMinimumHeight(ALTO_CABECERA + filas * ALTO_FILA + ALTO_LEYENDA + 8);
    setMinimumWidth(ANCHO_ETIQUETA + n * 16 + 10);
    updateGeometry();
    update();
}

void WidgetEstados::setInstante(int t) { t_ = t; update(); }

qreal WidgetEstados::anchoCelda() const {
    int n = datos_ ? std::max<int>(1, (int)datos_->size()) : 1;
    return (width() - ANCHO_ETIQUETA - 10.0) / n;
}

void WidgetEstados::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!datos_ || !ps_ || datos_->empty()) return;
    const qreal cw = anchoCelda();
    const int n = (int)datos_->size();
    QFont f = font(); f.setPointSizeF(8);
    p.setFont(f);

    // Cabecera de tiempos
    int paso = cw < 18 ? 2 : 1;
    for (int t = 0; t < n; t += paso) {
        p.setPen(t == t_ ? Tema::coral : Tema::textoSuave);
        p.drawText(QRectF(ANCHO_ETIQUETA + t * cw, 0, cw * paso, ALTO_CABECERA),
                   Qt::AlignLeft | Qt::AlignVCenter, QString::number(t));
    }

    // Filas: una por proceso
    for (int j = 0; j < (int)ps_->size(); ++j) {
        qreal y = ALTO_CABECERA + j * ALTO_FILA;
        p.setPen(Qt::NoPen);
        p.setBrush(Tema::colorProceso(j + 1));
        p.drawEllipse(QPointF(10, y + ALTO_FILA / 2.0), 5, 5);
        p.setPen(Tema::texto);
        QFont fb = f; fb.setBold(true);
        p.setFont(fb);
        p.drawText(QRectF(20, y, ANCHO_ETIQUETA - 22, ALTO_FILA), Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromStdString((*ps_)[j].nombre));
        p.setFont(f);

        for (int t = 0; t < n; ++t) {
            Estado e = (*datos_)[t].estados[j];
            if (e == Estado::NoLlegado) continue;
            QRectF celda(ANCHO_ETIQUETA + t * cw + 0.5, y + 4, cw - 1, ALTO_FILA - 8);
            QColor c = Tema::colorEstado(e);
            if (e == Estado::Terminado) c = QColor(0xEC, 0xEE, 0xF3);
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawRect(celda);
        }
    }

    // Columna del instante actual
    QRectF col(ANCHO_ETIQUETA + t_ * cw, ALTO_CABECERA - 2, cw, ps_->size() * ALTO_FILA + 4);
    p.setPen(QPen(Tema::oscuro, 1.6));
    p.setBrush(Qt::NoBrush);
    p.drawRect(col);

    // Leyenda
    qreal ly = ALTO_CABECERA + ps_->size() * ALTO_FILA + 18, lx = ANCHO_ETIQUETA;
    struct L { Estado e; const char* t; };
    const L ley[] = { {Estado::EsperandoMemoria, "Esperando memoria"}, {Estado::Listo, "Listo (en memoria)"},
                      {Estado::Ejecutando, "Ejecutando (CPU)"}, {Estado::Terminado, "Terminado"},
                      {Estado::Rechazado, "Rechazado"} };
    for (const L& l : ley) {
        QColor c = l.e == Estado::Terminado ? QColor(0xEC, 0xEE, 0xF3) : Tema::colorEstado(l.e);
        dibujarLeyenda(p, lx, ly, c, l.t);
        lx += 150;
    }
}

void WidgetEstados::mousePressEvent(QMouseEvent* e) {
    if (!datos_ || datos_->empty()) return;
    int t = int((e->position().x() - ANCHO_ETIQUETA) / anchoCelda());
    if (t >= 0 && t < (int)datos_->size()) emit instanteElegido(t);
}

// =====================================================================
//                         BARRAS AGRUPADAS
// =====================================================================
WidgetBarras::WidgetBarras(QWidget* parent) : QWidget(parent) { setMinimumHeight(240); }

void WidgetBarras::setDatos(const QStringList& g, const std::vector<Serie>& s, const QString& u) {
    grupos_ = g; series_ = s; unidad_ = u;
    update();
}

void WidgetBarras::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (grupos_.isEmpty() || series_.empty()) return;

    double maximo = 1;
    for (const Serie& s : series_)
        for (double v : s.valores) maximo = std::max(maximo, v);
    maximo = std::ceil(maximo / 20.0) * 20.0;

    QRectF a(44, 34, width() - 60, height() - 70);
    QFont f = font(); f.setPointSizeF(8);
    p.setFont(f);
    for (int k = 0; k <= 4; ++k) {
        double v = maximo * k / 4;
        qreal y = a.bottom() - a.height() * k / 4;
        p.setPen(QPen(QColor(0xEE, 0xF1, 0xF5), 1));
        p.drawLine(QPointF(a.left(), y), QPointF(a.right(), y));
        p.setPen(Tema::textoSuave);
        p.drawText(QRectF(0, y - 8, 38, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(v, 'f', 0) + unidad_);
    }

    const int G = grupos_.size(), S = (int)series_.size();
    qreal anchoGrupo = a.width() / G;
    qreal anchoBarra = std::min<qreal>(34, anchoGrupo * 0.7 / S);
    for (int g = 0; g < G; ++g) {
        qreal x0 = a.left() + g * anchoGrupo + (anchoGrupo - anchoBarra * S - 6 * (S - 1)) / 2;
        for (int s = 0; s < S; ++s) {
            double v = g < (int)series_[s].valores.size() ? series_[s].valores[g] : 0;
            qreal h = a.height() * v / maximo;
            QRectF r(x0 + s * (anchoBarra + 6), a.bottom() - h, anchoBarra, h);
            p.setPen(Qt::NoPen);
            p.setBrush(series_[s].color);
            p.drawRoundedRect(r, 2, 2);
            p.setPen(Tema::texto);
            p.drawText(QRectF(r.left() - 10, r.top() - 16, r.width() + 20, 14), Qt::AlignCenter,
                       QString::number(v, 'f', 1));
        }
        p.setPen(Tema::texto);
        QFont fb = f; fb.setBold(true); p.setFont(fb);
        p.drawText(QRectF(a.left() + g * anchoGrupo, a.bottom() + 6, anchoGrupo, 16), Qt::AlignCenter, grupos_[g]);
        p.setFont(f);
    }

    qreal lx = a.left();
    for (const Serie& s : series_) {
        p.setPen(Qt::NoPen);
        p.setBrush(s.color);
        p.drawRoundedRect(QRectF(lx, 8, 12, 12), 2, 2);
        p.setPen(Tema::textoSuave);
        p.drawText(QPointF(lx + 17, 18), s.nombre);
        lx += 150;
    }
}
