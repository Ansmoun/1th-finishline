/* Conversor JOE->OBJ headless derivado de VDrift tools/modelconvert
 * (https://github.com/VDrift/vdrift, GPL v3). Elimina glut/glew: la
 * conversion no usa GL, solo lee el VERTEXARRAY y lo escribe como OBJ.
 *
 * Semantica oficial preservada (src/graphics/model_joe03.cpp):
 * - dedup de vertices por el trio (vertexIndex, textureIndex, normalIndex)
 * - normales del archivo tal cual por vertice (aristas duras intactas)
 * - NeedsNormalSwap (swap Y<->Z si >25% de caras desacuerda con su normal)
 */
#include "model_joe03.h"
#include "model_obj.h"
#include <iostream>

int main(int argc, char * argv[])
{
	if (argc < 3)
	{
		std::cout << "usage: vdconv <in.joe> <out.obj>" << std::endl;
		return 2;
	}
	ModelJoe03 joe;
	if (!joe.Load(argv[1], std::cerr))
	{
		std::cerr << "load failed" << std::endl;
		return 1;
	}
	ModelObj obj("", std::cerr);
	Model * m = &obj;
	if (!m->Load(joe.GetVertexArray(), std::cerr))
	{
		std::cerr << "varray transfer failed" << std::endl;
		return 1;
	}
	if (!obj.Save(argv[2], std::cerr))
	{
		std::cerr << "save failed" << std::endl;
		return 1;
	}
	std::cout << "converted " << argv[1] << " -> " << argv[2] << std::endl;
	return 0;
}
