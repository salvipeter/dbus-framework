#include <OpenMesh/Core/IO/MeshIO.hh>

#include "mesh.hh"

Mesh::Mesh(std::string filename) : Object(filename) {
  reload();
}

Mesh::~Mesh() {
}

void Mesh::draw(const Visualization &vis) const {
  if (vis.type != VisType::CONTOURS)
    return Object::draw(vis);

  size_t res = vis.contours;

  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1, 1);

  glColor3d(1.0, 1.0, 1.0);
  for (auto f : mesh.faces()) {
    glBegin(GL_POLYGON);
    for (auto v : f.vertices()) {
      auto p = mesh.point(v);
      glNormal3d(0.0, 0.0, 1.0);
      glVertex3d(p[0], p[1], 0);
    }
    glEnd();
  }

  glPolygonMode(GL_FRONT, GL_LINE);
  glLineWidth(3.0);
  glColor3d(1.0, 0.0, 0.0);
  glDisable(GL_LIGHTING);

  for (auto f : mesh.faces()) {
    std::vector<Vector> tri;
    for (auto v : f.vertices())
      tri.push_back(mesh.point(v));
    
    auto drawLine = [&](size_t i, size_t j, size_t k) {
      auto di = tri[i][2], dj = tri[j][2], dk = tri[k][2];
      for (size_t t = 1; t < res; ++t) {
        auto d = (double)t / res;
        auto alpha = (d - di) / (dj - di);
        auto beta = (d - dj) / (dk - dj);
        if (0 <= alpha && alpha <= 1 && 0 <= beta && beta <= 1) {
          auto p = tri[i] * (1 - alpha) + tri[j] * alpha;
          auto q = tri[j] * (1 - beta) + tri[k] * beta;
          glBegin(GL_LINE_STRIP);
          glVertex3d(p[0], p[1], 0);
          glVertex3d(q[0], q[1], 0);
          glEnd();
        }
      }
    };

    drawLine(0, 1, 2);
    drawLine(1, 2, 0);
    drawLine(2, 0, 1);
  }

  glEnable(GL_LIGHTING);
  glLineWidth(1.0);
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void Mesh::drawWithNames(const Visualization &vis) const {
  if (!vis.show_wireframe)
    return;
  for (auto v : mesh.vertices()) {
    glPushName(v.idx());
    glRasterPos3dv(mesh.point(v).data());
    glPopName();
  }
}

Vector Mesh::postSelection(int selected) {
  return mesh.point(BaseMesh::VertexHandle(selected));
}

void Mesh::movement(int selected, const Vector &pos) {
  mesh.set_point(BaseMesh::VertexHandle(selected), pos);
}

bool Mesh::reload() {
  if (!OpenMesh::IO::read_mesh(mesh, filename))
    return false;
  updateBaseMesh();
  return true;
}
