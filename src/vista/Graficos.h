#pragma once
#include <QWidget>
#include <vector>
#include "../modelo/Simulador.h"

// ===== Mapa de memoria en el instante t (barra horizontal a escala) =====
class WidgetMemoria : public QWidget {
public:
    explicit WidgetMemoria(QWidget* parent = nullptr);
    void mostrar(const Instantanea* s, const std::vector<Proceso>* ps, TipoParticion tipo);
protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent* e) override;
private:
    QRectF areaBarra() const;
    QRectF rectBloque(const Bloque& b) const;
    const Instantanea* s_ = nullptr;
    const std::vector<Proceso>* ps_ = nullptr;
    TipoParticion tipo_ = TipoParticion::Dinamica;
};

// ===== Dona: usado / fragmentación interna / libre =====
class WidgetDona : public QWidget {
public:
    explicit WidgetDona(QWidget* parent = nullptr);
    void mostrar(const Instantanea* s);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    const Instantanea* s_ = nullptr;
};

// ===== Evolución de %U, %FI y %FE a lo largo del tiempo =====
class WidgetEvolucion : public QWidget {
    Q_OBJECT
public:
    explicit WidgetEvolucion(QWidget* parent = nullptr);
    void setDatos(const std::vector<Instantanea>* datos);
    void setInstante(int t);
signals:
    void instanteElegido(int t);
protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
private:
    QRectF areaGrafico() const;
    int instanteEnX(qreal x) const;
    const std::vector<Instantanea>* datos_ = nullptr;
    int t_ = 0;
};

// ===== Diagrama de estados por proceso (tipo Gantt) =====
class WidgetEstados : public QWidget {
    Q_OBJECT
public:
    explicit WidgetEstados(QWidget* parent = nullptr);
    void setDatos(const std::vector<Instantanea>* datos, const std::vector<Proceso>* ps);
    void setInstante(int t);
signals:
    void instanteElegido(int t);
protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
private:
    qreal anchoCelda() const;
    static constexpr int ANCHO_ETIQUETA = 70, ALTO_FILA = 26, ALTO_CABECERA = 22, ALTO_LEYENDA = 30;
    const std::vector<Instantanea>* datos_ = nullptr;
    const std::vector<Proceso>* ps_ = nullptr;
    int t_ = 0;
};

// ===== Barras agrupadas para comparar políticas =====
class WidgetBarras : public QWidget {
public:
    struct Serie { QString nombre; QColor color; std::vector<double> valores; };
    explicit WidgetBarras(QWidget* parent = nullptr);
    void setDatos(const QStringList& grupos, const std::vector<Serie>& series, const QString& unidad);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QStringList grupos_;
    std::vector<Serie> series_;
    QString unidad_;
};
