#include "Pch.h"
#include "DirectXMath.h"

namespace Math {

    uint32_t DivideAndRoundUp(uint32_t inNominator, uint32_t inDenominator)
    {
        return (inNominator + inDenominator - 1) / inDenominator;
    }

    uint32_t NumberOfMipmapLevels(uint32_t inWidth, uint32_t inHeight)
    {
        uint32_t levels = 1;
        while ((inWidth | inHeight) >> levels)
            levels++;
        return levels;
    }

    Int3 NumberOfThreadGroups(uint32_t inThreadsX, uint32_t inGroupSizeX, uint32_t inThreadsY, uint32_t inGroupSizeY, uint32_t inThreadsZ, uint32_t inGroupSizeZ)
    {
        Int3 groups;
        groups.x = DivideAndRoundUp(inThreadsX, inGroupSizeX);
        groups.y = DivideAndRoundUp(inThreadsY, inGroupSizeY);
        groups.z = DivideAndRoundUp(inThreadsZ, inGroupSizeZ);
        return groups;
    }

    Int3 NumberOfThreadGroups(const Int3& inNumThreads, const Int3& inThreadGroupSize)
    {
        Int3 groups;
        groups.x = DivideAndRoundUp(inNumThreads.x, inThreadGroupSize.x);
        groups.y = DivideAndRoundUp(inNumThreads.y, inThreadGroupSize.y);
        groups.z = DivideAndRoundUp(inNumThreads.z, inThreadGroupSize.z);
        return groups;
    }

    Matrix CreatePerspectiveMatrix(float inFOV, float inAspectRatio, float inNearPlane, float inFarPlane)
    {
        using namespace DirectX;
        Matrix R;
        XMStoreFloat4x4(&R, XMMatrixPerspectiveFovLH(inFOV, inAspectRatio, inNearPlane, inFarPlane));
        return R;
    }

    Matrix CreatePerspectiveOffCenterMatrix(float inLeft, float inRight, float inBottom, float inTop, float inNearPlane, float inFarPlane)
    {
        using namespace DirectX;
        Matrix R;
        XMStoreFloat4x4(&R, XMMatrixPerspectiveOffCenterLH(inLeft, inRight, inBottom, inTop, inNearPlane, inFarPlane));
        return R;
    }

    Matrix CreateOrthographicMatrix(float inWidth, float inHeight, float inNearPlane, float inFarPlane)
    {
        using namespace DirectX;
        Matrix R;
        XMStoreFloat4x4(&R, XMMatrixOrthographicLH(inWidth, inHeight, inNearPlane, inFarPlane));
        return R;
    }

    Matrix CreateOrthographicOffCenterMatrix(float inLeft, float inRight, float inBottom, float inTop, float inNearPlane, float inFarPlane)
    {
        using namespace DirectX;
        Matrix R;
        XMStoreFloat4x4(&R, XMMatrixOrthographicOffCenterLH(inLeft, inRight, inBottom, inTop, inNearPlane, inFarPlane));
        return R;
    }

    Matrix CreateLookAtMatrix(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inUp)
    {
        using namespace DirectX;
        Matrix R;
        const XMVECTOR position = XMLoadFloat3(&inPosition);
        const XMVECTOR target = XMLoadFloat3(&inTarget);
        const XMVECTOR up = XMLoadFloat3(&inUp);
        XMStoreFloat4x4(&R, XMMatrixLookAtLH(position, target, up));
        return R;
    }

    Matrix CreateLookToMatrix(const Vector3& inPosition, const Vector3& inDirection, const Vector3& inUp)
    {
        using namespace DirectX;
        Matrix R;
        const XMVECTOR position = XMLoadFloat3(&inPosition);
        const XMVECTOR direction = XMLoadFloat3(&inDirection);
        const XMVECTOR up = XMLoadFloat3(&inUp);
        XMStoreFloat4x4(&R, XMMatrixLookToLH(position, direction, up));
        return R;
    }

    Matrix InverseRigidTransform(const Matrix& inMat)
    {
        // TODO: For now, since this will work
        return inMat.Invert();

        // using namespace DirectX;
        // Vector3 translation = inMat.Translation();
        // 
        // // Store the input matrix as a 3x3 matrix
        // XMMATRIX matrix = XMLoadFloat4x4(&inMat);
        // 
        // XMFLOAT3X3 m;
        // XMStoreFloat3x3(&m, matrix);
        // 
        // matrix = XMLoadFloat3x3(&m);
        // XMMatrixTranspose(matrix);
        // 
        // XMVECTOR v = XMVector3Transform(translation, matrix);
        // v = XMVectorNegate(v);
        // 
        // XMStoreFloat3(&translation, v);
        // Matrix output = matrix;
        // output.Translation(v);
        // 
        // glm::mat3 m = inMat;
        // m = glm::transpose(m);
        // glm::mat4 out_mat = m;
        // 
        // const glm::vec3& translatition = inMat[3];
        // SetTranslation(out_mat, -(m * translatition));
        // return out_mat;
    }

}
