///////////////////////////////////////////////////////////////////////////////
// Filename: terrainclass.cpp
///////////////////////////////////////////////////////////////////////////////
#include "terrainclass.h"


TerrainClass::TerrainClass()
{
    m_OpenGLPtr = 0;
    m_heightMap = 0;
    m_terrainModel = 0;
}


TerrainClass::TerrainClass(const TerrainClass& other)
{
}


TerrainClass::~TerrainClass()
{
}


bool TerrainClass::Initialize(OpenGLClass* OpenGL, char* setupFilename)
{
    char terrainFilename[256];
    float heightScale;
    bool result;



    // Store a pointer to the OpenGL object.
    m_OpenGLPtr = OpenGL;

    // Get the terrain filename, dimensions, and so forth from the setup file.
    result = LoadSetupFile(setupFilename, terrainFilename, heightScale);
    if(!result)
    {
        return false;
    }


    // Initialize the terrain height map with the data from the bitmap file.
    result = LoadBitmapHeightMap(terrainFilename);
    if(!result)
    {
        return false;
    }

    // Setup the X and Z coordinates for the height map as well as scale the terrain height by the height scale value.
    SetTerrainCoordinates(heightScale);

    // Now build the 3D model of the terrain.
    BuildTerrainModel();

    // We can now release the height map since it is no longer needed in memory once the 3D terrain model has been built.
    // ReleaseHeightMap();

    // Initialize the vertex and index buffer that hold the geometry for the terrain.
    result = InitializeBuffers();
    if(!result)
    {
        return false;
    }

    // Release the terrain model now that the rendering buffers have been loaded.
    ReleaseTerrainModel();


    return true;
}


void TerrainClass::Shutdown()
{
    // Release the vertex and index buffers.
    ShutdownBuffers();
    if (m_heightMap)
    {
        delete[] m_heightMap;
        m_heightMap = 0;
    }
    if (m_BaseHeight)
    {
        delete[] m_BaseHeight;
        m_BaseHeight = nullptr;
    }

    // Release the pointer to the OpenGL object.
    m_OpenGLPtr = 0;

    return;
}


bool TerrainClass::Render()
{
    // Put the vertex and index buffers on the graphics pipeline to prepare them for drawing.
    RenderBuffers();

    return true;
}


bool TerrainClass::LoadSetupFile(char* filename, char* terrainFilename, float& heightScale)
{
    ifstream fin;
    char input;


    // Open the setup file.  If it could not open the file then exit.
    fin.open(filename);
    if(fin.fail())
    {
        return false;
    }

    // Read up to the terrain file name.
    fin.get(input);
    while(input != ':')
    {
        fin.get(input);
    }

    // Read in the terrain file name.
    fin >> terrainFilename;

    // Read up to the value of terrain height.
    fin.get(input);
    while(input != ':')
    {
        fin.get(input);
    }

    // Read in the terrain height.
    fin >> m_terrainHeight;

    // Read up to the value of terrain width.
    fin.get(input);
    while(input != ':')
    {
        fin.get(input);
    }

    // Read in the terrain width.
    fin >> m_terrainWidth;

    // Read up to the value of terrain height scaling.
    fin.get(input);
    while(input != ':')
    {
        fin.get(input);
    }

    // Read in the terrain height scaling.
    fin >> heightScale;

    // Close the setup file.
    fin.close();

    return true;
}


bool TerrainClass::LoadBitmapHeightMap(char* terrainFilename)
{
    FILE* filePtr;
    unsigned char* bitmapImage;
    unsigned char fileHeader[54];
    unsigned long count;
    int height, width, imageSize, i, j, k, index, error;
    unsigned char pixelHeight;


    // Start by creating the array structure to hold the height map data.
    m_heightMap = new HeightMapType[m_terrainWidth * m_terrainHeight];

    // Open the bitmap map file in binary.
    filePtr = fopen(terrainFilename, "rb");
    if(filePtr == NULL)
    {
        return false;
    }

    // Read in the bitmap file header which is 54 bytes.
    count = fread(fileHeader, sizeof(unsigned char), 54, filePtr);
    if(count != 54)
    {
        return false;
    }

    // Get the width and height integers from the unsigned char header data.
    height = (int)fileHeader[23];
    height <<= 8;
    height += (int)fileHeader[22];

    width = (int)fileHeader[19];
    width <<= 8;
    width += (int)fileHeader[18];

    // Make sure the height map dimensions are the same as the terrain dimensions for easy 1 to 1 mapping.
    if((height != m_terrainHeight) || (width != m_terrainWidth))
    {
        return false;
    }

    // Calculate the size of the bitmap image data.
    // Since we use non-divide by 2 dimensions (eg. 257x257) we need to add an extra byte to each line.
    imageSize = m_terrainHeight * ((m_terrainWidth * 3) + 1);

    // Allocate memory for the bitmap image data.
    bitmapImage = new unsigned char[imageSize];

    // Read in the bitmap image data.
    count = fread(bitmapImage, 1, imageSize, filePtr);
    if(count != imageSize)
    {
        return false;
    }

    // Close the file.
    error = fclose(filePtr);
    if(error != 0)
    {
        return false;
    }

    // Initialize the position in the image data buffer.
    k=0;

    // Read the image data into the height map array.
    for(j=0; j<m_terrainHeight; j++)
    {
        for(i=0; i<m_terrainWidth; i++)
	{
	    // Bitmaps are upside down so load bottom to top into the height map array.
	    index = (m_terrainWidth * (m_terrainHeight - 1 - j)) + i;

	    // Get the grey scale pixel value from the bitmap image data at this location.
	    pixelHeight = bitmapImage[k];

	    // Store the pixel value as the height at this point in the height map array.
	    m_heightMap[index].y = (float)pixelHeight;

	    // Increment the bitmap image data index.
	    k+=3;
	}

	// Compensate for the extra byte at end of each line in non-divide by 2 bitmaps (eg. 257x257).
	k++;
    }

    // Release the bitmap image data now that the height map array has been loaded.
    delete [] bitmapImage;
    bitmapImage = 0;

    return true;
}


void TerrainClass::SetTerrainCoordinates(float heightScale)
{
    int i, j, index;


    // Loop through all the elements in the height map array and adjust their coordinates correctly.
    for(j=0; j<m_terrainHeight; j++)
    {
        for(i=0; i<m_terrainWidth; i++)
	{
	    index = (m_terrainWidth * j) + i;

	    // Set the X and Z coordinates.
	    m_heightMap[index].x = (float)i;
	    m_heightMap[index].z = -(float)j;

	    // Move the terrain depth into the positive range.  For example from (0, -256) to (256, 0).
	    m_heightMap[index].z += (float)(m_terrainHeight - 1);

	    // Scale the height.
	    m_heightMap[index].y /= heightScale;
	}
    }

    return;
}


void TerrainClass::BuildTerrainModel()
{
    int vertexCount, i, j, index, index1, index2, index3, index4;


    // Calculate the number of vertices in the 3D terrain model.
    vertexCount = (m_terrainHeight - 1) * (m_terrainWidth - 1) * 6;

    // Create the 3D terrain model array.
    m_terrainModel = new ModelType[vertexCount];
    m_BaseHeight = new float[vertexCount];

    

    // Initialize the index into the height map array.
    index = 0;

    // Load the 3D terrain model with the height map terrain data.
    // We will be creating 2 triangles for each of the four points in a quad.
    for(j=0; j<(m_terrainHeight-1); j++)
    {
        for(i=0; i<(m_terrainWidth-1); i++)
	{
	    // Get the indexes to the four points of the quad.
	    index1 = (m_terrainWidth * j) + i;          // Upper left.
	    index2 = (m_terrainWidth * j) + (i+1);      // Upper right.
	    index3 = (m_terrainWidth * (j+1)) + i;      // Bottom left.
	    index4 = (m_terrainWidth * (j+1)) + (i+1);  // Bottom right.

	    // Now create two triangles for that quad.
	    // Triangle 1 - Upper left.
	    m_terrainModel[index].x = m_heightMap[index1].x;
	    m_terrainModel[index].y = m_heightMap[index1].y;
	    m_terrainModel[index].z = m_heightMap[index1].z;

	    index++;

	    // Triangle 1 - Upper right.
	    m_terrainModel[index].x = m_heightMap[index2].x;
	    m_terrainModel[index].y = m_heightMap[index2].y;
	    m_terrainModel[index].z = m_heightMap[index2].z;
	    
        index++;

	    // Triangle 1 - Bottom left.
	    m_terrainModel[index].x = m_heightMap[index3].x;
	    m_terrainModel[index].y = m_heightMap[index3].y;
	    m_terrainModel[index].z = m_heightMap[index3].z;
	    index++;

	    // Triangle 2 - Bottom left.
	    m_terrainModel[index].x = m_heightMap[index3].x;
	    m_terrainModel[index].y = m_heightMap[index3].y;
	    m_terrainModel[index].z = m_heightMap[index3].z;
	    index++;

	    // Triangle 2 - Upper right.
	    m_terrainModel[index].x = m_heightMap[index2].x;
	    m_terrainModel[index].y = m_heightMap[index2].y;
	    m_terrainModel[index].z = m_heightMap[index2].z;
	    index++;

	    // Triangle 2 - Bottom right.
	    m_terrainModel[index].x = m_heightMap[index4].x;
	    m_terrainModel[index].y = m_heightMap[index4].y;
	    m_terrainModel[index].z = m_heightMap[index4].z;
	    index++;
	}
    }
    for (int z = 0; z < m_terrainHeight; z++)
    {
        for (int x = 0; x < m_terrainWidth; x++)
        {
            int idx = z * m_terrainWidth + x;
            m_BaseHeight[idx] = m_heightMap[idx].y;
        }
    }


    return;
}


void TerrainClass::ReleaseHeightMap()
{
    // Release the height map array.
    if(m_heightMap)
    {
        delete [] m_heightMap;
	m_heightMap = 0;
    }

    return;
}


void TerrainClass::ReleaseTerrainModel()
{
    // Release the terrain model data.
    if(m_terrainModel)
    {
        delete [] m_terrainModel;
	m_terrainModel = 0;
    }

    return;
}


bool TerrainClass::InitializeBuffers()
{
    VertexType* vertices;
    unsigned int* indices;
    int i;
    float red, green, blue;


    // Set the color of the terrain grid.
    red = 0.0f;
    green = 0.8f;
    blue = 1.0f;

    // Calculate the number of vertices in the terrain.
    m_vertexCount = (m_terrainHeight - 1) * (m_terrainWidth - 1) * 6;
    
    // Set the index count to the same as the vertex count.
    m_indexCount = m_vertexCount;

    // Create the vertex array.
    vertices = new VertexType[m_vertexCount];

    // Create the index array.
    indices = new unsigned int[m_indexCount];

    // Load the vertex array and index array with 3D terrain model data.
    for(i=0; i<m_vertexCount; i++)
    {
        vertices[i].x = m_terrainModel[i].x;
	vertices[i].y = m_terrainModel[i].y;
	vertices[i].z = m_terrainModel[i].z;
	vertices[i].r = red;
        vertices[i].g = green;
        vertices[i].b = blue;
	indices[i] = i;
    }

    // Allocate an OpenGL vertex array object.
    m_OpenGLPtr->glGenVertexArrays(1, &m_vertexArrayId);

    // Bind the vertex array object to store all the buffers and vertex attributes we create here.
    m_OpenGLPtr->glBindVertexArray(m_vertexArrayId);

    // Generate an ID for the vertex buffer.
    m_OpenGLPtr->glGenBuffers(1, &m_vertexBufferId);

    // Bind the vertex buffer and load the vertex (position and color) data into the vertex buffer.
    m_OpenGLPtr->glBindBuffer(GL_ARRAY_BUFFER, m_vertexBufferId);
    m_OpenGLPtr->glBufferData(GL_ARRAY_BUFFER, m_vertexCount * sizeof(VertexType), vertices, GL_DYNAMIC_DRAW);

    // Enable the two vertex array attributes.
    m_OpenGLPtr->glEnableVertexAttribArray(0);  // Vertex position.
    m_OpenGLPtr->glEnableVertexAttribArray(1);  // Vertex color.

    // Specify the location and format of the position portion of the vertex buffer.
    m_OpenGLPtr->glVertexAttribPointer(0, 3, GL_FLOAT, false, sizeof(VertexType), 0);

    // Specify the location and format of the color portion of the vertex buffer.
    m_OpenGLPtr->glVertexAttribPointer(1, 3, GL_FLOAT, false, sizeof(VertexType), (unsigned char*)NULL + (3 * sizeof(float)));

    // Generate an ID for the index buffer.
    m_OpenGLPtr->glGenBuffers(1, &m_indexBufferId);

    // Bind the index buffer and load the index data into it.
    m_OpenGLPtr->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_indexBufferId);
    m_OpenGLPtr->glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_indexCount* sizeof(unsigned int), indices, GL_STATIC_DRAW);

    // Now that the buffers have been loaded we can release the array data.
    delete [] vertices;
    vertices = 0;

    delete [] indices;
    indices = 0;

    return true;
}


void TerrainClass::ShutdownBuffers()
{
    // Release the vertex array object.
    m_OpenGLPtr->glBindVertexArray(0);
    m_OpenGLPtr->glDeleteVertexArrays(1, &m_vertexArrayId);

    // Release the vertex buffer.
    m_OpenGLPtr->glBindBuffer(GL_ARRAY_BUFFER, 0);
    m_OpenGLPtr->glDeleteBuffers(1, &m_vertexBufferId);

    // Release the index buffer.
    m_OpenGLPtr->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    m_OpenGLPtr->glDeleteBuffers(1, &m_indexBufferId);

    return;
}


void TerrainClass::RenderBuffers()
{
    // Bind the vertex array object that stored all the information about the vertex and index buffers.
    m_OpenGLPtr->glBindVertexArray(m_vertexArrayId);

    // Render the vertex buffer as triangles using the index buffer.
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, 0);

    return;
}

void TerrainClass::SetHeightAt(int x, int z, float height)
{
    int index = (z * m_terrainWidth) + x;
    if (index < 0 || index >= (m_terrainWidth * m_terrainHeight))
        return;

    m_heightMap[index].y = height;
}

void TerrainClass::UpdateVertexBuffer()
{
    m_OpenGLPtr->glBindBuffer(GL_ARRAY_BUFFER, m_vertexBufferId);

    VertexType* vertices = (VertexType*)m_OpenGLPtr->glMapBuffer(
        GL_ARRAY_BUFFER,
        GL_WRITE_ONLY
    );

    if (!vertices)
        return;

    int index = 0;
    for (int z = 0; z < m_terrainHeight - 1; z++)
    {
        for (int x = 0; x < m_terrainWidth - 1; x++)
        {
            int i1 = (z * m_terrainWidth) + x;
            int i2 = i1 + 1;
            int i3 = i1 + m_terrainWidth;
            int i4 = i3 + 1;

            vertices[index++].y = m_heightMap[i1].y;
            vertices[index++].y = m_heightMap[i2].y;
            vertices[index++].y = m_heightMap[i3].y;

            vertices[index++].y = m_heightMap[i3].y;
            vertices[index++].y = m_heightMap[i2].y;
            vertices[index++].y = m_heightMap[i4].y;
        }
    }

    m_OpenGLPtr->glUnmapBuffer(GL_ARRAY_BUFFER);
}

float TerrainClass::GetBaseHeight(int index) 
{
    return m_BaseHeight[index];
}