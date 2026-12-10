// Sprites da leva Parapuã (elementos indígenas tradicionais e bio-sci-fi na floresta):
//  · Indígenas: oka, maloca, okara (praça central), canoa, igarité, jangada
//  · Sci-fi na floresta (Tekotaba Parapuã): oka_sci, maloca_sci, praca_sci,
//    barreira_sci, lab_sci, skiff_sci, luzponte_sci
//  · Props de pincel (aldeia): "oka" e "oka_sci" (com h.big = maloca)

#include "CartoSprites.h"
#include "CartoSpritesKit.h"

#include <QLinearGradient>
#include <QPainterPath>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>
#include <vector>

namespace carto::spr {

using namespace kit;

namespace {

// Anéis elípticos empilhados (perfil { rx, ry, z }) no sistema de um Loc ou ponto
Faces elipDome(const Loc& L, const std::vector<std::array<double, 3>>& prof, int n, const RGB& col,
               const std::function<Deco(int, int, int)>& deco = {})
{
    Faces f;
    const double c = L.c, s = L.s;
    auto P = [&](double a, double rx, double ry, double z) {
        const double lx = std::cos(a) * rx, ly = std::sin(a) * ry;
        return V3{ L.x + c * lx - s * ly, L.y + s * lx + c * ly, z };
    };
    for (size_t i = 0; i + 1 < prof.size(); i++) {
        const auto& p0 = prof[i];
        const auto& p1 = prof[i + 1];
        const RGB ringCol = sc(col, 0.92 + 0.08 * double(i) / std::max<size_t>(1, prof.size() - 1));
        const V3 center = { L.x, L.y, (p0[2] + p1[2]) * 0.5 };
        for (int k = 0; k < n; k++) {
            const double a0 = double(k) / n * M_PI * 2;
            const double a1 = double(k + 1) / n * M_PI * 2;
            Deco d = deco ? deco(static_cast<int>(i), k, n) : Deco();
            f.push_back(face({ P(a0, p0[0], p0[1], p0[2]), P(a1, p0[0], p0[1], p0[2]),
                               P(a1, p1[0], p1[1], p1[2]), P(a0, p1[0], p1[1], p1[2]) },
                             ringCol, center, std::move(d)));
        }
    }
    return f;
}

void drawSimpleFlame(QPainter& p, const Cam& cam, const V3& at, double h)
{
    const QPointF b = cam.proj(at[0], at[1], at[2]);
    const QPointF t = cam.proj(at[0], at[1], at[2] + h);
    const double hh = std::max(2.6, std::hypot(t.x() - b.x(), t.y() - b.y()));
    const double w = hh * 0.45;
    QRadialGradient gr(b.x(), b.y() - hh * 0.35, hh * 1.15);
    gr.setColorAt(0, QColor(255, 210, 90, 210));
    gr.setColorAt(1, QColor(255, 110, 30, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(gr);
    p.drawEllipse(QPointF(b.x(), b.y() - hh * 0.3), hh * 1.15, hh * 1.15);

    QPainterPath outer;
    outer.moveTo(b.x() - w, b.y());
    outer.quadTo(b.x() - w * 0.9, b.y() - hh * 0.6, b.x(), b.y() - hh);
    outer.quadTo(b.x() + w * 0.9, b.y() - hh * 0.6, b.x() + w, b.y());
    outer.closeSubpath();
    p.setBrush(QColor(255, 130, 38, 240));
    p.drawPath(outer);

    QPainterPath inner;
    inner.moveTo(b.x() - w * 0.48, b.y());
    inner.quadTo(b.x() - w * 0.4, b.y() - hh * 0.4, b.x(), b.y() - hh * 0.65);
    inner.quadTo(b.x() + w * 0.4, b.y() - hh * 0.4, b.x() + w * 0.48, b.y());
    inner.closeSubpath();
    p.setBrush(QColor(255, 240, 145, 245));
    p.drawPath(inner);
}

// ── 1. OKA (tradicional) ──
void drawOkaGeom(QPainter& p, double x, double y, double yaw, double v, double scK, const Cam& cam)
{
    Art tmp; tmp.x = x; tmp.y = y; tmp.yaw = yaw; tmp.v = v;
    const Loc L(tmp);
    const RGB straw = mix({ 196, 166, 98 }, { 172, 136, 74 }, v);
    const RGB wood = { 104, 72, 46 };
    groundShadow(p, cam, x, y, 3.2 * scK, 0.28);

    const std::vector<std::array<double, 3>> prof = {
        { 2.9 * scK, 2.5 * scK, 0.0 },
        { 2.85 * scK, 2.45 * scK, 1.0 * scK },
        { 2.35 * scK, 2.0 * scK, 2.2 * scK },
        { 1.45 * scK, 1.25 * scK, 3.25 * scK },
        { 0.35 * scK, 0.30 * scK, 3.95 * scK },
        { 0.0, 0.0, 4.1 * scK },
    };
    Faces f = elipDome(L, prof, 12, straw, [scK](int ring, int k, int) -> Deco {
        return [ring, k, scK](QPainter& q, const PtFn& pt, double kk) {
            if (ring == 0 && k == 0) {
                q.fillPath(pathOf({ pt(0.25, 0), pt(0.75, 0), pt(0.7, 0.78), pt(0.3, 0.78) }), QColor(36, 24, 16, 225));
            }
            if (ring >= 1 && ring <= 3) {
                strokeLines(q, rgb({ 124, 96, 52 }, kk, 0.45), std::max(0.5, 0.7 * scK));
                line(q, pt(0.0, 0.5), pt(1.0, 0.5));
            }
        };
    });
    // estacas na base e ponta central de madeira
    for (int i = 0; i < 6; i++) {
        const double a = i / 6.0 * M_PI * 2 + 0.5;
        append(f, beamFaces(L(std::cos(a) * 2.7 * scK, std::sin(a) * 2.3 * scK, 0),
                            L(std::cos(a) * 2.5 * scK, std::sin(a) * 2.15 * scK, 1.4 * scK), 0.14 * scK, 0.14 * scK, wood));
    }
    append(f, beamFaces(L(0, 0, 3.7 * scK), L(0, 0, 4.55 * scK), 0.18 * scK, 0.18 * scK, wood));
    drawFaces(p, f, cam);
}

void drawOka(QPainter& p, const Art& b, const Cam& cam)
{
    drawOkaGeom(p, b.x, b.y, b.yaw, b.v, 1.0, cam);
}

// ── 2. MALOCA (casa comunal tradicional alongada) ──
void drawMalocaGeom(QPainter& p, double x, double y, double yaw, double v, double scK, const Cam& cam)
{
    Art tmp; tmp.x = x; tmp.y = y; tmp.yaw = yaw; tmp.v = v;
    const Loc L(tmp);
    const RGB straw = mix({ 186, 152, 88 }, { 164, 128, 68 }, v);
    const RGB wall = { 126, 92, 58 };
    const RGB wood = { 88, 60, 38 };
    groundShadow(p, cam, x, y, 5.2 * scK, 0.28);

    // parede baixa
    Faces f = elipDome(L, {
        { 5.4 * scK, 3.0 * scK, 0.0 },
        { 5.3 * scK, 2.95 * scK, 1.15 * scK },
    }, 14, wall, [](int, int k, int n) -> Deco {
        if (k == 0 || k == n / 2) {
            return [](QPainter& q, const PtFn& pt, double) {
                q.fillPath(pathOf({ pt(0.22, 0), pt(0.78, 0), pt(0.72, 0.85), pt(0.28, 0.85) }), QColor(34, 22, 14, 225));
            };
        }
        return {};
    });

    // teto curvo de palha em 4 camadas
    append(f, elipDome(L, {
        { 5.6 * scK, 3.2 * scK, 1.05 * scK },
        { 4.9 * scK, 2.6 * scK, 2.4 * scK },
        { 3.8 * scK, 1.65 * scK, 3.65 * scK },
        { 2.5 * scK, 0.65 * scK, 4.5 * scK },
        { 1.8 * scK, 0.0, 4.75 * scK },
    }, 14, straw, [scK](int ring, int, int) -> Deco {
        return [ring, scK](QPainter& q, const PtFn& pt, double kk) {
            if (ring < 3) {
                strokeLines(q, rgb({ 118, 90, 48 }, kk, 0.42), std::max(0.5, 0.7 * scK));
                line(q, pt(0.0, 0.45), pt(1.0, 0.45));
            }
        };
    }));
    // cumeeira e dois esteios nas pontas
    append(f, beamFaces(L(-2.8 * scK, 0, 4.72 * scK), L(2.8 * scK, 0, 4.72 * scK), 0.24 * scK, 0.24 * scK, wood));
    for (int sg : { -1, 1 }) {
        append(f, beamFaces(L(sg * 5.25 * scK, 0, 0), L(sg * 4.9 * scK, 0, 2.6 * scK), 0.22 * scK, 0.22 * scK, wood));
    }
    drawFaces(p, f, cam);
}

void drawMaloca(QPainter& p, const Art& b, const Cam& cam)
{
    drawMalocaGeom(p, b.x, b.y, b.yaw, b.v, 1.0, cam);
}

// ── 3. OKARA (praça central de aldeia com fogueira, bancos e poste cerimonial) ──
void drawOkara(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB dirt = { 176, 138, 96 };
    const RGB stone = { 138, 132, 122 };
    const RGB wood = { 102, 70, 44 };
    const RGB paint = { 190, 68, 46 };

    Faces f;
    // terreiro circular de terra batida
    std::vector<V3> disc;
    const int dn = 18;
    for (int i = 0; i < dn; i++) {
        const double a = i / double(dn) * M_PI * 2;
        disc.push_back(L(std::cos(a) * 6.8, std::sin(a) * 6.8, 0.04));
    }
    f.push_back(flatPoly(disc, dirt, L(0, 0, 0.04), [](QPainter& q, const PtFn& pt, double kk) {
        strokeLines(q, rgb({ 136, 102, 68 }, kk, 0.45), 0.9);
        q.drawEllipse(pt(0.5, 0.5), 14, 10);
    }));

    // pedras em volta do terreiro + bancos de tronco
    for (int i = 0; i < 14; i++) {
        const double a = i / 14.0 * M_PI * 2 + 0.15;
        const P2 q = L.at(std::cos(a) * 6.6, std::sin(a) * 6.6);
        append(f, blobFaces(q[0], q[1], 0.08, 0.42, 0.28, 5, 2, stone, 10 + i, 0.2));
    }
    for (int i = 0; i < 5; i++) {
        const double a = i / 5.0 * M_PI * 2 + 0.4;
        const P2 q = L.at(std::cos(a) * 3.8, std::sin(a) * 3.8);
        append(f, boxFaces(q[0], q[1], b.yaw + a + M_PI / 2, 1.9, 0.55, 0.04, 0.48, wood));
    }

    // poste cerimonial pintado
    const P2 tp = L.at(-2.2, -1.2);
    append(f, taperFaces(tp[0], tp[1], 0.34, 0.28, 0.04, 3.4, 8, wood, [paint](int k) -> Deco {
        if (k % 2 == 0) {
            return [paint](QPainter& q, const PtFn& pt, double kk) {
                quad(q, pt, 0.15, 0.85, 0.35, 0.55, rgb(paint, kk));
                quad(q, pt, 0.15, 0.85, 0.72, 0.88, rgb({ 230, 214, 180 }, kk));
            };
        }
        return {};
    }));

    // fogueira central
    for (int i = 0; i < 8; i++) {
        const double a = i / 8.0 * M_PI * 2;
        const P2 q = L.at(std::cos(a) * 0.95, std::sin(a) * 0.95);
        append(f, boxFaces(q[0], q[1], a, 0.36, 0.28, 0.04, 0.28, stone));
    }
    append(f, beamFaces(L(-0.7, -0.35, 0.12), L(0.7, 0.35, 0.38), 0.22, 0.22, { 78, 52, 34 }));
    append(f, beamFaces(L(-0.55, 0.45, 0.12), L(0.55, -0.45, 0.38), 0.22, 0.22, { 78, 52, 34 }));
    drawFaces(p, f, cam);
    drawSimpleFlame(p, cam, L(0, 0, 0.28), 1.45);
}

// ── 4. CANOA / UBÁ (embarcação tradicional esguia) ──
void drawCanoa(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB hull = { 96, 62, 38 };
    const RGB inside = { 132, 94, 60 };
    const RGB oar = { 164, 128, 86 };
    foam(p, cam, { b.x, b.y }, 3.8, 0.95, b.yaw, 0.52);

    const std::vector<P2> out = { { -3.4, 0 }, { -2.4, 0.42 }, { -0.8, 0.66 }, { 0.8, 0.66 }, { 2.4, 0.42 }, { 3.4, 0 } };
    auto raise = [](double x) { return std::pow(std::max(0.0, std::fabs(x) - 2.1), 1.5) * 0.34; };
    Faces f;
    for (size_t i = 0; i + 1 < out.size(); i++) {
        const double x0 = out[i][0], y0 = out[i][1], x1 = out[i + 1][0], y1 = out[i + 1][1];
        const double z0 = 0.55 + raise(x0), z1 = 0.55 + raise(x1);
        for (int sg : { -1, 1 }) {
            f.push_back(face({ L(x0, sg * y0, z0), L(x1, sg * y1, z1), L(x1, sg * y1 * 0.6, 0.0), L(x0, sg * y0 * 0.6, 0.0) },
                             hull, L(0, 0, 0.25)));
        }
        f.push_back(flatPoly({ L(x0, -y0 * 0.72, z0 - 0.12), L(x1, -y1 * 0.72, z1 - 0.12),
                               L(x1, y1 * 0.72, z1 - 0.12), L(x0, y0 * 0.72, z0 - 0.12) },
                             inside, L(0, 0, 0.35)));
    }
    for (double bx : { -1.2, 0.0, 1.2 }) {
        append(f, beamFaces(L(bx, -0.56, 0.46), L(bx, 0.56, 0.46), 0.18, 0.1, oar));
    }
    append(f, beamFaces(L(-0.6, 0.55, 0.54), L(0.4, 1.65, 0.02), 0.1, 0.1, oar));
    drawFaces(p, f, cam);
}

// ── 5. IGARITÉ (canoa grande com toldo de palha) ──
void drawIgarite(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB hull = { 104, 68, 42 };
    const RGB deck = { 146, 108, 70 };
    const RGB straw = { 196, 166, 102 };
    const RGB wood = { 84, 56, 36 };
    foam(p, cam, { b.x, b.y }, 5.4, 1.5, b.yaw, 0.55);

    const std::vector<P2> out = { { -5.0, 0 }, { -3.8, 0.78 }, { -1.5, 1.2 }, { 1.5, 1.2 }, { 3.8, 0.76 }, { 5.0, 0 } };
    auto raise = [](double x) { return std::pow(std::max(0.0, std::fabs(x) - 3.0), 1.5) * 0.35; };
    Faces f;
    for (size_t i = 0; i + 1 < out.size(); i++) {
        const double x0 = out[i][0], y0 = out[i][1], x1 = out[i + 1][0], y1 = out[i + 1][1];
        const double z0 = 0.8 + raise(x0), z1 = 0.8 + raise(x1);
        for (int sg : { -1, 1 }) {
            f.push_back(face({ L(x0, sg * y0, z0), L(x1, sg * y1, z1), L(x1, sg * y1 * 0.65, 0), L(x0, sg * y0 * 0.65, 0) },
                             hull, L(0, 0, 0.35)));
        }
        f.push_back(flatPoly({ L(x0, -y0 * 0.8, z0 - 0.15), L(x1, -y1 * 0.8, z1 - 0.15),
                               L(x1, y1 * 0.8, z1 - 0.15), L(x0, y0 * 0.8, z0 - 0.15) },
                             deck, L(0, 0, 0.5)));
    }
    // toldo arqueado de palha na metade traseira (-2.6 a +0.6)
    const int segs = 6;
    for (int i = 0; i < segs; i++) {
        const double a0 = double(i) / segs * M_PI, a1 = double(i + 1) / segs * M_PI;
        const double y0 = std::cos(a0) * 1.15, z0 = 0.8 + std::sin(a0) * 1.35;
        const double y1 = std::cos(a1) * 1.15, z1 = 0.8 + std::sin(a1) * 1.35;
        f.push_back(flatPoly({ L(-2.5, y0, z0), L(0.5, y0, z0), L(0.5, y1, z1), L(-2.5, y1, z1) }, straw, L(-1.0, 0, 1.5)));
    }
    for (double tx : { -2.4, -0.9, 0.4 }) {
        append(f, beamFaces(L(tx, -1.1, 0.72), L(tx, -1.1, 1.15), 0.12, 0.12, wood));
        append(f, beamFaces(L(tx, 1.1, 0.72), L(tx, 1.1, 1.15), 0.12, 0.12, wood));
    }
    // remo de popa e bandeira/mastro pequeno na proa
    append(f, beamFaces(L(-4.2, 0, 0.9), L(-5.8, 0.35, -0.15), 0.14, 0.14, wood));
    append(f, beamFaces(L(2.4, 0, 0.7), L(2.4, 0, 2.9), 0.14, 0.14, wood));
    drawFaces(p, f, cam);
}

// ── 6. JANGADA (balsa de troncos com vela triangular) ──
void drawJangada(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB logCol = { 132, 98, 62 };
    const RGB wood = { 94, 66, 42 };
    const RGB sail = { 236, 228, 206 };
    foam(p, cam, { b.x, b.y }, 4.2, 2.2, b.yaw, 0.5);

    Faces f;
    for (int i = -2; i <= 2; i++) {
        const double ly = i * 0.48;
        const double taper = 1.0 - std::abs(i) * 0.08;
        append(f, beamFaces(L(-3.2 * taper, ly, 0.16), L(3.4 * taper, ly, 0.24), 0.42, 0.32, sc(logCol, 0.94 + (i % 2 ? 0.06 : 0.0))));
    }
    for (double bx : { -2.0, 0.0, 2.0 }) {
        append(f, beamFaces(L(bx, -1.2, 0.36), L(bx, 1.2, 0.36), 0.22, 0.14, wood));
    }
    // banco de madeira e mastro curvado com vela triangular
    append(f, boxFaces(L.at(-1.1, 0)[0], L.at(-1.1, 0)[1], b.yaw, 0.9, 1.1, 0.36, 0.85, wood));
    append(f, beamFaces(L(0.6, 0, 0.36), L(0.4, 0, 5.4), 0.18, 0.18, wood));
    append(f, beamFaces(L(0.55, 0, 1.2), L(-2.4, 0.15, 2.1), 0.12, 0.12, wood));
    f.push_back(flatPoly({ L(0.4, 0, 5.35), L(0.55, 0, 1.25), L(-2.3, 0.15, 2.15) }, sail, L(-0.4, 0, 2.8)));
    drawFaces(p, f, cam);
}

// ── 7. OKA_SCI (Oka Ressonante - bio-sci-fi na floresta) ──
void drawOkaSciGeom(QPainter& p, double x, double y, double yaw, double scK, const Cam& cam)
{
    Art tmp; tmp.x = x; tmp.y = y; tmp.yaw = yaw;
    const Loc L(tmp);
    const RGB shell = { 216, 224, 214 };
    const RGB rib = { 56, 70, 74 };
    const RGB cyan = { 84, 232, 206 };
    groundShadow(p, cam, x, y, 3.6 * scK, 0.3);

    Faces f = elipDome(L, {
        { 3.1 * scK, 2.75 * scK, 0.0 },
        { 3.0 * scK, 2.65 * scK, 1.15 * scK },
        { 2.45 * scK, 2.15 * scK, 2.55 * scK },
        { 1.4 * scK, 1.25 * scK, 3.75 * scK },
        { 0.3 * scK, 0.28 * scK, 4.45 * scK },
    }, 12, shell, [cyan, scK](int ring, int k, int) -> Deco {
        return [ring, k, cyan, scK](QPainter& q, const PtFn& pt, double kk) {
            if (ring == 0 && k == 0) {
                q.fillPath(pathOf({ pt(0.25, 0), pt(0.75, 0), pt(0.68, 0.8), pt(0.32, 0.8) }), QColor(22, 42, 46, 235));
                strokeLines(q, rgb(cyan, 1.0, 0.9), std::max(0.8, 1.1 * scK));
                q.drawPath(pathOf({ pt(0.26, 0), pt(0.32, 0.8), pt(0.68, 0.8), pt(0.74, 0) }));
            }
            if (ring == 2) quad(q, pt, 0.05, 0.95, 0.4, 0.56, rgb(cyan, std::max(0.7, kk), 0.72));
        };
    });
    // costelas metálicas externas e anel luminoso no topo
    for (int i = 0; i < 6; i++) {
        const double a = i / 6.0 * M_PI * 2 + 0.52;
        append(f, tube({ L(std::cos(a) * 3.15 * scK, std::sin(a) * 2.8 * scK, 0.0),
                         L(std::cos(a) * 2.55 * scK, std::sin(a) * 2.25 * scK, 2.5 * scK),
                         L(std::cos(a) * 0.45 * scK, std::sin(a) * 0.4 * scK, 4.45 * scK) },
                       0.16 * scK, 0.1 * scK, rib));
    }
    append(f, elipDome(L, { { 0.48 * scK, 0.42 * scK, 4.35 * scK }, { 0.28 * scK, 0.25 * scK, 4.8 * scK } }, 8, cyan));
    drawFaces(p, f, cam);
    glowAt(p, cam, L(0, 0, 4.55 * scK), 2.4 * scK, cyan, 0.48, 3);
}

void drawOkaSci(QPainter& p, const Art& b, const Cam& cam)
{
    drawOkaSciGeom(p, b.x, b.y, b.yaw, 1.0, cam);
}

// ── 8. MALOCA_SCI (Maloca Tecnológica de Parapuã) ──
void drawMalocaSciGeom(QPainter& p, double x, double y, double yaw, double scK, const Cam& cam)
{
    Art tmp; tmp.x = x; tmp.y = y; tmp.yaw = yaw;
    const Loc L(tmp);
    const RGB shell = { 210, 220, 212 };
    const RGB rib = { 54, 68, 74 };
    const RGB cyan = { 92, 238, 214 };
    groundShadow(p, cam, x, y, 5.6 * scK, 0.3);

    Faces f = elipDome(L, {
        { 5.8 * scK, 3.3 * scK, 0.0 },
        { 5.6 * scK, 3.2 * scK, 1.3 * scK },
        { 4.7 * scK, 2.55 * scK, 2.9 * scK },
        { 3.3 * scK, 1.5 * scK, 4.3 * scK },
        { 2.1 * scK, 0.45 * scK, 5.1 * scK },
    }, 14, shell, [cyan](int ring, int k, int n) -> Deco {
        return [ring, k, n, cyan](QPainter& q, const PtFn& pt, double kk) {
            if (ring == 0 && (k == 0 || k == n / 2)) {
                q.fillPath(pathOf({ pt(0.24, 0), pt(0.76, 0), pt(0.7, 0.85), pt(0.3, 0.85) }), QColor(20, 44, 48, 235));
            }
            if (ring == 2) quad(q, pt, 0.08, 0.92, 0.42, 0.58, rgb(cyan, std::max(0.75, kk), 0.72));
        };
    });
    // 4 arcos/costelas externas ao longo do eixo X
    for (double rx : { -3.2, -1.1, 1.1, 3.2 }) {
        const double ry = 3.25 * std::sqrt(std::max(0.15, 1.0 - (rx * rx) / (5.8 * 5.8))) * scK;
        const double rz = (4.6 - std::abs(rx) * 0.25) * scK;
        append(f, tube({ L(rx * scK, -ry, 0), L(rx * scK, -ry * 0.78, rz * 0.68), L(rx * scK, 0, rz),
                         L(rx * scK, ry * 0.78, rz * 0.68), L(rx * scK, ry, 0) }, 0.2 * scK, 0.2 * scK, rib));
    }
    // claraboia dorsal luminosa
    append(f, boxFaces(x, y, yaw, 4.4 * scK, 0.72 * scK, 4.95 * scK, 5.35 * scK, cyan));
    drawFaces(p, f, cam);
    glowAt(p, cam, L(0, 0, 5.3 * scK), 3.4 * scK, cyan, 0.42, 4);
}

void drawMalocaSci(QPainter& p, const Art& b, const Cam& cam)
{
    drawMalocaSciGeom(p, b.x, b.y, b.yaw, 1.0, cam);
}

// ── 9. PRACA_SCI (Praça Central / Auditório em Plataformas Concêntricas de Parapuã) ──
void drawPracaSci(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB stoneA = { 198, 204, 196 };
    const RGB stoneB = { 168, 178, 170 };
    const RGB wood = { 112, 82, 54 };
    const RGB cyan = { 92, 242, 218 };
    const RGB gold = { 236, 202, 118 };

    Faces f;
    // 3 anéis escalonados do auditório (plataforma externa, média e interna)
    auto addDisc = [&](double r, double z0, double z1, const RGB& col, const RGB* rim = nullptr) {
        append(f, taperFaces(b.x, b.y, r, r * 0.98, z0, z1, 18, col));
        std::vector<V3> top;
        for (int i = 0; i < 18; i++) { const double a = i / 18.0 * M_PI * 2; top.push_back(L(std::cos(a) * r * 0.98, std::sin(a) * r * 0.98, z1)); }
        f.push_back(flatPoly(top, rim ? *rim : sc(col, 1.04), L(0, 0, z1)));
    };
    addDisc(8.4, 0.0, 0.45, stoneB);
    addDisc(6.1, 0.45, 0.95, stoneA);
    addDisc(3.7, 0.95, 1.45, wood);

    // plataforma elevada dos anciãos em um dos lados (como no auditório de Parapuã)
    const P2 ep = L.at(-4.9, 0);
    append(f, boxFaces(ep[0], ep[1], b.yaw, 2.2, 4.0, 0.95, 2.25, stoneA));
    append(f, boxFaces(ep[0], ep[1], b.yaw, 2.35, 4.15, 2.25, 2.45, gold));

    // 4 pilares de insígnias ao redor do núcleo
    for (int i = 0; i < 4; i++) {
        const double a = i / 4.0 * M_PI * 2 + M_PI / 4;
        const P2 q = L.at(std::cos(a) * 3.2, std::sin(a) * 3.2);
        append(f, taperFaces(q[0], q[1], 0.28, 0.18, 1.45, 3.6, 6, { 62, 76, 78 }, [cyan](int k) -> Deco {
            if (k % 2 == 0) return [cyan](QPainter& q2, const PtFn& pt, double) { quad(q2, pt, 0.25, 0.75, 0.25, 0.85, rgb(cyan, 1.0, 0.88)); };
            return {};
        }));
    }
    // núcleo central de ondas estacionárias (anéis concêntricos)
    append(f, elipDome(L, { { 1.3, 1.3, 1.45 }, { 1.15, 1.15, 1.75 } }, 12, cyan));
    append(f, blobFaces(b.x, b.y, 3.3, 0.85, 0.85, 10, 5, cyan, seedOf(b, 12), 0.05));
    drawFaces(p, f, cam);
    glowAt(p, cam, L(0, 0, 3.3), 4.6, cyan, 0.65, 6);
}

// ── 10. BARREIRA_SCI (Torre Emissora de Barreira / Ondas Estacionárias) ──
void drawBarreiraSci(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB baseCol = { 132, 144, 142 };
    const RGB spireCol = { 62, 76, 82 };
    const RGB cyan = { 86, 240, 224 };
    groundShadow(p, cam, b.x, b.y, 4.2, 0.28);

    Faces f = taperFaces(b.x, b.y, 3.3, 2.8, 0.0, 0.75, 10, baseCol);
    append(f, taperFaces(b.x, b.y, 2.4, 1.9, 0.75, 1.3, 10, sc(baseCol, 1.08)));

    // duas hastes orgânicas que convergem para segurar o anel emissor
    for (int sg : { -1, 1 }) {
        append(f, tube({ L(0, sg * 1.7, 1.2), L(0, sg * 2.1, 4.8), L(0, sg * 1.35, 8.6), L(0, sg * 0.45, 11.4) },
                       0.65, 0.28, spireCol));
    }
    // anel suspenso entre as hastes
    for (int i = 0; i < 12; i++) {
        const double a0 = i / 12.0 * M_PI * 2, a1 = (i + 1) / 12.0 * M_PI * 2;
        append(f, beamFaces(L(0, std::cos(a0) * 1.55, 8.6 + std::sin(a0) * 1.55),
                            L(0, std::cos(a1) * 1.55, 8.6 + std::sin(a1) * 1.55), 0.26, 0.26, cyan));
    }
    append(f, blobFaces(b.x, b.y, 8.6, 0.7, 0.7, 8, 4, { 215, 255, 248 }, seedOf(b, 5), 0.04));
    drawFaces(p, f, cam);

    // véu translúcido da barreira (arco de campo estacionário)
    std::vector<QPointF> arc;
    for (int i = 0; i <= 14; i++) {
        const double t = -1.0 + 2.0 * i / 14.0;
        const V3 v = L(0, t * 3.8, 1.3 + std::sqrt(std::max(0.0, 1.0 - t * t)) * 6.8);
        arc.push_back(cam.proj(v[0], v[1], v[2]));
    }
    const QPointF c = cam.proj(b.x, b.y, 5.0);
    QRadialGradient gr(c, 36);
    gr.setColorAt(0, QColor(120, 255, 236, 130));
    gr.setColorAt(1, QColor(40, 190, 180, 28));
    p.setBrush(gr);
    p.setPen(pen(QColor(150, 255, 240, 180), 1.2));
    p.drawPath(pathOf(arc));
    glowAt(p, cam, L(0, 0, 8.6), 4.8, cyan, 0.7, 6);
}

// ── 11. LAB_SCI (Laboratório / Cúpula de Ressonância integrada à floresta) ──
void drawLabSci(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB stone = { 164, 170, 162 };
    const RGB glass = { 132, 224, 214 };
    const RGB rib = { 66, 82, 84 };
    const RGB leafA = { 54, 114, 58 };
    const RGB leafB = { 74, 138, 66 };
    const RGB cyan = { 104, 248, 222 };
    groundShadow(p, cam, b.x, b.y, 6.2, 0.28);

    Faces f = taperFaces(b.x, b.y, 5.2, 4.9, 0.0, 1.2, 14, stone);
    // tufos de mata abraçando a base do laboratório
    for (int i = 0; i < 6; i++) {
        const double a = i / 6.0 * M_PI * 2 + 0.3;
        const P2 q = L.at(std::cos(a) * 5.0, std::sin(a) * 5.0);
        append(f, blobFaces(q[0], q[1], 1.1, 1.45, 1.25, 7, 4, i % 2 ? leafA : leafB, seedOf(b, 30 + i), 0.2));
    }
    // cúpula geodésica e nervuras
    append(f, elipDome(L, {
        { 4.6, 4.6, 1.2 },
        { 4.15, 4.15, 3.1 },
        { 3.0, 3.0, 4.9 },
        { 1.4, 1.4, 6.05 },
        { 0.0, 0.0, 6.35 },
    }, 12, glass));
    for (int i = 0; i < 6; i++) {
        const double a = i / 6.0 * M_PI * 2;
        append(f, tube({ L(std::cos(a) * 4.7, std::sin(a) * 4.7, 1.2),
                         L(std::cos(a) * 3.15, std::sin(a) * 3.15, 4.9),
                         L(0, 0, 6.42) }, 0.2, 0.14, rib));
    }
    // antena / ressonador no topo
    append(f, beamFaces(L(0, 0, 6.3), L(0, 0, 7.9), 0.22, 0.22, rib));
    drawFaces(p, f, cam);
    glowAt(p, cam, L(0, 0, 4.2), 4.0, cyan, 0.55, 5);
    glowAt(p, cam, L(0, 0, 7.9), 1.8, cyan, 0.65, 3);
}

// ── 12. SKIFF_SCI (Embarcação Fluvial Sci-Fi inspirada em canoa) ──
void drawSkiffSci(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB hull = { 220, 228, 222 };
    const RGB trim = { 56, 72, 78 };
    const RGB cyan = { 90, 240, 216 };
    foam(p, cam, { b.x, b.y }, 5.0, 1.35, b.yaw, 0.6);

    const std::vector<P2> out = { { -4.6, 0 }, { -3.4, 0.68 }, { -1.2, 1.02 }, { 1.4, 0.98 }, { 3.5, 0.58 }, { 4.7, 0 } };
    auto raise = [](double x) { return std::pow(std::max(0.0, std::fabs(x) - 2.6), 1.4) * 0.35; };
    Faces f;
    for (size_t i = 0; i + 1 < out.size(); i++) {
        const double x0 = out[i][0], y0 = out[i][1], x1 = out[i + 1][0], y1 = out[i + 1][1];
        const double z0 = 0.72 + raise(x0), z1 = 0.72 + raise(x1);
        for (int sg : { -1, 1 }) {
            f.push_back(face({ L(x0, sg * y0, z0), L(x1, sg * y1, z1), L(x1, sg * y1 * 0.68, 0.05), L(x0, sg * y0 * 0.68, 0.05) },
                             hull, L(0, 0, 0.3), [cyan](QPainter& q, const PtFn& pt, double) {
                                 quad(q, pt, 0.05, 0.95, 0.65, 0.78, rgb(cyan, 1.0, 0.75));
                             }));
        }
        f.push_back(flatPoly({ L(x0, -y0 * 0.76, z0 - 0.12), L(x1, -y1 * 0.76, z1 - 0.12),
                               L(x1, y1 * 0.76, z1 - 0.12), L(x0, y0 * 0.76, z0 - 0.12) },
                             trim, L(0, 0, 0.45)));
    }
    // arco estabilizador luminoso sobre o convés + propulsor traseiro
    append(f, tube({ L(-1.4, -1.05, 0.7), L(-1.6, -0.75, 2.2), L(-1.7, 0, 2.65),
                     L(-1.6, 0.75, 2.2), L(-1.4, 1.05, 0.7) }, 0.18, 0.18, trim));
    append(f, boxFaces(L.at(-3.4, 0)[0], L.at(-3.4, 0)[1], b.yaw, 1.0, 0.7, 0.65, 1.15, cyan));
    drawFaces(p, f, cam);
    glowAt(p, cam, L(-3.8, 0, 0.9), 2.4, cyan, 0.65, 3);
}

// ── 13. LUZPONTE_SCI (Ponte de Luz Sólida de Parapuã) ──
void drawLuzPonteSci(QPainter& p, const Art& b, const Cam& cam)
{
    const Loc L(b);
    const RGB stone = { 136, 144, 140 };
    const RGB trim = { 62, 76, 80 };
    const RGB cyan = { 108, 246, 224 };

    Faces f;
    // dois pilares nas extremidades (-5.8 e +5.8 no eixo X)
    for (int sg : { -1, 1 }) {
        const P2 q = L.at(sg * 5.8, 0);
        append(f, boxFaces(q[0], q[1], b.yaw, 1.6, 2.6, 0.0, 1.5, stone));
        for (int side : { -1, 1 }) {
            const P2 ob = L.at(sg * 5.8, side * 1.1);
            append(f, taperFaces(ob[0], ob[1], 0.34, 0.2, 1.5, 4.1, 6, trim, [cyan](int k) -> Deco {
                if (k % 2 == 0) return [cyan](QPainter& q2, const PtFn& pt, double) { quad(q2, pt, 0.25, 0.75, 0.2, 0.85, rgb(cyan, 1.0, 0.9)); };
                return {};
            }));
        }
    }
    // arco translúcido da ponte de luz sólida em segmentos curvos
    const int segs = 10;
    for (int i = 0; i < segs; i++) {
        const double t0 = -1.0 + 2.0 * i / segs;
        const double t1 = -1.0 + 2.0 * (i + 1) / segs;
        const double x0 = t0 * 5.4, x1 = t1 * 5.4;
        const double z0 = 1.4 + (1.0 - t0 * t0) * 1.35;
        const double z1 = 1.4 + (1.0 - t1 * t1) * 1.35;
        f.push_back(flatPoly({ L(x0, -1.05, z0), L(x1, -1.05, z1), L(x1, 1.05, z1), L(x0, 1.05, z0) },
                             cyan, L(0, 0, 2.2), [](QPainter& q, const PtFn& pt, double) {
                                 quad(q, pt, 0.0, 1.0, 0.12, 0.88, QColor(210, 255, 246, 125));
                             }));
    }
    drawFaces(p, f, cam);
    glowAt(p, cam, L(-5.8, 0, 3.2), 2.5, cyan, 0.55, 4);
    glowAt(p, cam, L(5.8, 0, 3.2), 2.5, cyan, 0.55, 4);
    glowAt(p, cam, L(0, 0, 2.75), 3.2, cyan, 0.4, 4);
}

} // namespace

bool drawArtParapua(QPainter& p, const Art& a, const Cam& cam, const RGB&)
{
    const QString& k = a.kind;
    if (k == QLatin1String("oka")) drawOka(p, a, cam);
    else if (k == QLatin1String("maloca")) drawMaloca(p, a, cam);
    else if (k == QLatin1String("okara")) drawOkara(p, a, cam);
    else if (k == QLatin1String("canoa")) drawCanoa(p, a, cam);
    else if (k == QLatin1String("igarite")) drawIgarite(p, a, cam);
    else if (k == QLatin1String("jangada")) drawJangada(p, a, cam);
    else if (k == QLatin1String("oka_sci")) drawOkaSci(p, a, cam);
    else if (k == QLatin1String("maloca_sci")) drawMalocaSci(p, a, cam);
    else if (k == QLatin1String("praca_sci")) drawPracaSci(p, a, cam);
    else if (k == QLatin1String("barreira_sci")) drawBarreiraSci(p, a, cam);
    else if (k == QLatin1String("lab_sci")) drawLabSci(p, a, cam);
    else if (k == QLatin1String("skiff_sci")) drawSkiffSci(p, a, cam);
    else if (k == QLatin1String("luzponte_sci")) drawLuzPonteSci(p, a, cam);
    else return false;
    return true;
}

bool drawPropParapua(QPainter& p, const House& h, const Cam& cam)
{
    if (h.prop == QLatin1String("oka")) {
        if (h.big) drawMalocaGeom(p, h.x, h.y, h.yaw, h.v, 0.56, cam);
        else drawOkaGeom(p, h.x, h.y, h.yaw, h.v, 0.62, cam);
        return true;
    }
    if (h.prop == QLatin1String("oka_sci")) {
        if (h.big) drawMalocaSciGeom(p, h.x, h.y, h.yaw, 0.56, cam);
        else drawOkaSciGeom(p, h.x, h.y, h.yaw, 0.62, cam);
        return true;
    }
    return false;
}

} // namespace carto::spr
