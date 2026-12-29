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

    Uint3 NumberOfThreadGroups(uint32_t inThreadsX, uint32_t inGroupSizeX, uint32_t inThreadsY, uint32_t inGroupSizeY, uint32_t inThreadsZ, uint32_t inGroupSizeZ)
    {
        Uint3 groups;
        groups.x = DivideAndRoundUp(inThreadsX, inGroupSizeX);
        groups.y = DivideAndRoundUp(inThreadsY, inGroupSizeY);
        groups.z = DivideAndRoundUp(inThreadsZ, inGroupSizeZ);
        return groups;
    }

    Uint3 NumberOfThreadGroups(const Uint3& inNumThreads, const Uint3& inThreadGroupSize)
    {
        Uint3 groups;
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

    Matrix CreateWorldLookAtMatrix(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inUp)
    {
        Vector3 forward = inTarget - inPosition;
        forward.Normalize();

        Vector3 right = inUp.Cross(forward);
        right.Normalize();

        Vector3 up = forward.Cross(right);

        Matrix m;
        m.Right(right);
        m.Up(up);
        m.Backward(forward);
        m.Translation(inPosition);
        return m;
    }

    Matrix InverseRigidTransform(const Matrix& inMat)
    {
        // | R T |^-1   | Rt -Rt*T |
        // | 0 1 |    = |  0   1   |

        Matrix rotation = inMat;

        rotation.Translation(Vector3::Zero);
        rotation = rotation.Transpose();

        Vector3 translation = Vector3::Transform(inMat.Translation(), rotation);
        rotation.Translation(-translation);

        return rotation;

        // ...or, you can separate the rotation and translation into two (inversed) matrices and multiply them.
        // | R T |^-1   | 0 -T |   | Rt  0 |
        // | 0 1 |    = | 0  1 | * |  0  1 |

        // Matrix negated_translation = Matrix::Identity;
        // negated_translation.Translation(-inMat.Translation());
        // 
        // Matrix transposed_rotation = inMat;
        // transposed_rotation.Translation(Vector3::Zero);
        // transposed_rotation = transposed_rotation.Transpose();
        // 
        // return negated_translation * transposed_rotation;
    }

}
