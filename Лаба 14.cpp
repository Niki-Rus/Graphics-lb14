#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <algorithm>

using namespace std;

struct Color {
    int r, g, b;
};

struct Vec3 {
    double x, y, z;

    Vec3 operator+(const Vec3& v) const { return { x + v.x, y + v.y, z + v.z }; }
    Vec3 operator-(const Vec3& v) const { return { x - v.x, y - v.y, z - v.z }; }
    Vec3 operator*(double d) const { return { x * d, y * d, z * d }; }
    Vec3 operator/(double d) const { return { x / d, y / d, z / d }; }
};

double dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(Vec3 a, Vec3 b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Vec3 normalize(Vec3 v) {
    double l = sqrt(dot(v, v));
    if (l == 0) return { 0, 0, 0 };
    return v / l;
}

struct Face {
    vector<int> indices;
    Vec3 normal;
    bool visible;
    Color color;
};

struct Object {
    vector<Vec3> vertices;
    vector<Face> faces;
    Vec3 center;

    void calculate_center() {
        center = { 0, 0, 0 };
        for (const auto& v : vertices) {
            center = center + v;
        }
        center = center / vertices.size();
    }

    void calculate_normals() {
        for (auto& face : faces) {
            Vec3 v1 = vertices[face.indices[1]] - vertices[face.indices[0]];
            Vec3 v2 = vertices[face.indices[2]] - vertices[face.indices[1]];
            face.normal = normalize(cross(v1, v2));

            Vec3 to_center = center - vertices[face.indices[0]];
            if (dot(face.normal, to_center) > 0) {
                face.normal = face.normal * -1.0;
            }
        }
    }

    void apply_roberts(Vec3 view_dir) {
        for (auto& face : faces) {
            double res = dot(face.normal, view_dir);
            face.visible = (res > 0);
        }
    }

    void scale(double s) {
        for (auto& v : vertices) {
            v = v * s;
        }
        calculate_center();
    }

    void translate(Vec3 t) {
        for (auto& v : vertices) {
            v = v + t;
        }
        calculate_center();
    }
};

class Canvas {
public:
    int width, height;
    vector<Color> pixels;

    Canvas(int w, int h, Color bg) : width(w), height(h) {
        pixels.assign(w * h, bg);
    }

    void set_pixel(int x, int y, Color c) {
        if (x >= 0 && x < width && y >= 0 && y < height) {
            pixels[y * width + x] = c;
        }
    }

    void draw_line(int x1, int y1, int x2, int y2, Color c) {
        int dx = abs(x2 - x1);
        int dy = abs(y2 - y1);
        int sx = (x1 < x2) ? 1 : -1;
        int sy = (y1 < y2) ? 1 : -1;
        int err = dx - dy;

        while (true) {
            set_pixel(x1, y1, c);
            if (x1 == x2 && y1 == y2) break;
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x1 += sx; }
            if (e2 < dx) { err += dx; y1 += sy; }
        }
    }

    void save(const string& filename) {
        ofstream f(filename);
        f << "P3\n" << width << " " << height << "\n255\n";
        for (const auto& p : pixels) {
            f << p.r << " " << p.g << " " << p.b << " ";
        }
        f.close();
        cout << "File " << filename << " saved." << endl;
    }
};

struct Point2D {
    int x, y;
};

Point2D project(Vec3 v, int w, int h) {
    double iso_x = (v.x - v.z) * cos(0.5236);
    double iso_y = v.y + (v.x + v.z) * sin(0.5236);

    return {
        static_cast<int>(w / 2 + iso_x),
        static_cast<int>(h / 2 - iso_y)
    };
}

void draw_object(Canvas& canvas, const Object& obj) {
    for (const auto& face : obj.faces) {
        if (face.visible) {
            for (size_t i = 0; i < face.indices.size(); ++i) {
                Vec3 v1 = obj.vertices[face.indices[i]];
                Vec3 v2 = obj.vertices[face.indices[(i + 1) % face.indices.size()]];

                Point2D p1 = project(v1, canvas.width, canvas.height);
                Point2D p2 = project(v2, canvas.width, canvas.height);

                canvas.draw_line(p1.x, p1.y, p2.x, p2.y, face.color);
            }
        }
    }
}

Object create_truncated_pyramid(double base_s, double top_s, double h) {
    Object obj;
    obj.vertices = {
        {-base_s, -h / 2, -base_s}, {base_s, -h / 2, -base_s}, {base_s, -h / 2, base_s}, {-base_s, -h / 2, base_s},
        {-top_s, h / 2, -top_s}, {top_s, h / 2, -top_s}, {top_s, h / 2, top_s}, {-top_s, h / 2, top_s}
    };

    obj.faces = {
        {{0, 1, 5, 4}, {}, false, {255, 0, 0}},
        {{1, 2, 6, 5}, {}, false, {0, 255, 0}},
        {{2, 3, 7, 6}, {}, false, {0, 0, 255}},
        {{3, 0, 4, 7}, {}, false, {255, 255, 0}},
        {{3, 2, 1, 0}, {}, false, {0, 255, 255}},
        {{4, 5, 6, 7}, {}, false, {255, 0, 255}}
    };
    obj.calculate_center();
    obj.calculate_normals();
    return obj;
}

Object create_cylinder(double r, double h, int segments) {
    Object obj;
    for (int i = 0; i < segments; ++i) {
        double theta = 2.0 * 3.14159 * i / segments;
        obj.vertices.push_back({ r * cos(theta), -h / 2, r * sin(theta) });
        obj.vertices.push_back({ r * cos(theta), h / 2, r * sin(theta) });
    }

    vector<int> bot_indices, top_indices;
    for (int i = 0; i < segments; ++i) {
        int next = (i + 1) % segments;
        int b1 = 2 * i;
        int t1 = 2 * i + 1;
        int b2 = 2 * next;
        int t2 = 2 * next + 1;

        obj.faces.push_back({ {b1, b2, t2, t1}, {}, false, {50 + (i * 20) % 200, 100, 150} });
        bot_indices.push_back(b1);
        top_indices.insert(top_indices.begin(), t1);
    }
    reverse(bot_indices.begin(), bot_indices.end());
    obj.faces.push_back({ bot_indices, {}, false, {100, 100, 100} });
    obj.faces.push_back({ top_indices, {}, false, {150, 150, 150} });

    obj.calculate_center();
    obj.calculate_normals();
    return obj;
}

Object create_arbitrary() {
    Object obj;
    obj.vertices = {
        {0, 100, 0},
        {-60, 0, -60}, {60, 0, -60}, {60, 0, 60}, {-60, 0, 60},
        {0, -100, 0}
    };
    obj.faces = {
        {{0, 2, 1}, {}, false, {255, 100, 100}},
        {{0, 3, 2}, {}, false, {100, 255, 100}},
        {{0, 4, 3}, {}, false, {100, 100, 255}},
        {{0, 1, 4}, {}, false, {255, 255, 100}},
        {{5, 1, 2}, {}, false, {255, 100, 255}},
        {{5, 2, 3}, {}, false, {100, 255, 255}},
        {{5, 3, 4}, {}, false, {200, 200, 200}},
        {{5, 4, 1}, {}, false, {50, 50, 50}}
    };
    obj.calculate_center();
    obj.calculate_normals();
    return obj;
}

int main() {
    Canvas canvas(800, 600, { 255, 255, 255 });

    for (int x = 0; x < 800; x += 50) canvas.draw_line(x, 0, x, 600, { 220, 220, 220 });
    for (int y = 0; y < 600; y += 50) canvas.draw_line(0, y, 800, y, { 220, 220, 220 });

    Point2D origin = project({ 0,0,0 }, 800, 600);
    Point2D x_axis = project({ 300,0,0 }, 800, 600);
    Point2D y_axis = project({ 0,300,0 }, 800, 600);
    Point2D z_axis = project({ 0,0,300 }, 800, 600);

    canvas.draw_line(origin.x, origin.y, x_axis.x, x_axis.y, { 255, 0, 0 });
    canvas.draw_line(origin.x, origin.y, y_axis.x, y_axis.y, { 0, 255, 0 });
    canvas.draw_line(origin.x, origin.y, z_axis.x, z_axis.y, { 0, 0, 255 });

    Vec3 view_dir = normalize({ 1, 1, 1 });

    Object pyramid = create_truncated_pyramid(60, 30, 100);
    pyramid.translate({ -150, 0, 0 });
    pyramid.scale(1.2);
    pyramid.apply_roberts(view_dir);
    draw_object(canvas, pyramid);

    Object cylinder = create_cylinder(40, 120, 16);
    cylinder.translate({ 0, 0, -100 });
    cylinder.apply_roberts(view_dir);
    draw_object(canvas, cylinder);

    Object arbitrary = create_arbitrary();
    arbitrary.translate({ 150, 0, 100 });
    arbitrary.apply_roberts(view_dir);
    draw_object(canvas, arbitrary);

    canvas.save("result.ppm");
    return 0;
}