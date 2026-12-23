#include "polyscope/polyscope.h"
#include "polyscope/surface_mesh.h"
#include "obj_reader.h"
#include <algorithm>
#include <iostream>
#define GLM_ENABLE_EXPERIMENTAL
#include <unordered_map>
#include <set>
#include <chrono>
#include <string>
#include <glm/gtx/hash.hpp>



//ex2
void computeBoundingBox(const std::vector<glm::vec3>& points, glm::vec3& bmin, glm::vec3& bmax){
    bmin = points[0];
    bmax = points[0];
    for (const glm::vec3& p : points)
    {
        bmin = glm::min(bmin, p);
        bmax = glm::max(bmax, p);
    }
}

float getCellSize(const glm::vec3& bmin, const glm::vec3& bmax, int resolution){
    glm::vec3 d = bmax - bmin;
    return std::max(d.x, std::max(d.y, d.z)) / resolution;
}

glm::ivec3 getGridCoordinates(const glm::vec3& p, const glm::vec3& bmin, float cellSize){
    return glm::ivec3(glm::floor((p - bmin) / cellSize));
}

//ex3
int computeClusters(const std::vector<glm::vec3>& points, const glm::vec3& bmin,float cellSize, std::vector<int>& vertexCluster){
    std::unordered_map<glm::ivec3, int> cellToId;
    vertexCluster.resize(points.size());

    for (size_t i = 0; i < points.size(); i++){
        glm::ivec3 cell = getGridCoordinates(points[i], bmin, cellSize);

        if (cellToId.find(cell) == cellToId.end())
        {
            int newId = cellToId.size();
            cellToId[cell] = newId;
        }

        vertexCluster[i] = cellToId[cell];
    }

    return cellToId.size();
}

//ex4
void computeSimplifiedPoints(const std::vector<glm::vec3>& points, const std::vector<int>& vertexCluster, int nbClusters, std::vector<glm::vec3>& simplifiedPoints){
    simplifiedPoints.assign(nbClusters, glm::vec3(0.0f));
    std::vector<int> counts(nbClusters, 0);

    for (size_t i = 0; i < points.size(); i++){
        int g = vertexCluster[i];
        simplifiedPoints[g] += points[i];
        counts[g]++;
    }

    for (int g = 0; g < nbClusters; g++){
        simplifiedPoints[g] /= (float)counts[g];
    }
}

//ex5
void computeSimplifiedFaces(const std::vector<std::vector<int>>& faces, const std::vector<int>& vertexCluster, std::vector<std::vector<int>>& simplifiedFaces){
    simplifiedFaces.clear();
    std::set<std::set<int>> seen;

    for (const std::vector<int>& face : faces)
    {
        int a = vertexCluster[face[0]];
        int b = vertexCluster[face[1]];
        int c = vertexCluster[face[2]];

        std::set<int> triangle = {a, b, c};

        if (triangle.size() == 3 && seen.insert(triangle).second)
            simplifiedFaces.push_back({a, b, c});
    }
}



//ex6, en global
std::vector<glm::vec3> vertices;
std::vector<std::vector<int>> faces;
glm::vec3 bmin, bmax;
int resolution = 8;

void simplify(const std::string& name, float decalage)
{
    auto t0 = std::chrono::high_resolution_clock::now();

    float cellSize = getCellSize(bmin, bmax, resolution);

    std::vector<int> vertexCluster;
    int nbClusters = computeClusters(vertices, bmin, cellSize, vertexCluster);

    std::vector<glm::vec3> simplifiedPoints;
    computeSimplifiedPoints(vertices, vertexCluster, nbClusters, simplifiedPoints);

    std::vector<std::vector<int>> simplifiedFaces;
    computeSimplifiedFaces(faces, vertexCluster, simplifiedFaces);

    auto t1 = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    std::cout << "N = " << resolution << " : " << simplifiedPoints.size() << " sommets, " << simplifiedFaces.size() << " faces, " << ms << " ms" << std::endl;

    polyscope::getSurfaceMesh("input mesh")->addVertexScalarQuantity("cluster", vertexCluster)->setEnabled(true);

    auto simplifiedMesh = polyscope::registerSurfaceMesh(name, simplifiedPoints, simplifiedFaces);
    simplifiedMesh->resetTransform();
    simplifiedMesh->translate(glm::vec3(decalage, 0.0f, 0.0f));
}

void comparer()
{
    polyscope::removeSurfaceMesh("simplified mesh");
    int ancienne = resolution;
    float decalage = 8.0f;

    for (int n : {8, 16, 32, 64})
    {
        resolution = n;
        simplify("N = " + std::to_string(n), decalage);
        decalage += 8.0f;
    }

    resolution = ancienne;
    polyscope::view::resetCameraToHomeView();
}

void callback() {

    ImGui::PushItemWidth(100);
    ImGui::SliderInt("resolution", &resolution, 1, 128);
    if (ImGui::Button("simplifier"))
    {
        simplify("simplified mesh", -8.0f);
    }
    if (ImGui::Button("comparer 8 16 32 64"))
    {
        comparer();
    }
}

int main(int argc, char **argv) {

    // Options
    polyscope::options::autocenterStructures = true;
    polyscope::view::windowWidth = 1024;
    polyscope::view::windowHeight = 1024;

    // Initialize polyscope
    polyscope::init();


    readOBJ("../data/mesh/bunny.obj", vertices, faces);
    auto mesh = polyscope::registerSurfaceMesh("input mesh", vertices, faces);
    mesh->resetTransform();

    // Add the callback
    polyscope::state::userCallback = callback;

    //ex1
    std::cout << "Sommets : " << vertices.size() << std::endl;
    std::cout << "Faces : " << faces.size() << std::endl;

    computeBoundingBox(vertices, bmin, bmax);
    glm::vec3 dim = bmax - bmin;
    std::cout << "Boite : " << dim.x << " x " << dim.y << " x " << dim.z << std::endl;

    //ex2 a ex6
    simplify("simplified mesh", -8.0f);

    // Show the gui
    polyscope::show();

    return 0;
}
