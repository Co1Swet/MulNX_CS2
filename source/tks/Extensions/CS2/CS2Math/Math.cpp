#include "Math.hpp"

DirectX::XMFLOAT3 tks::Math::CameraKeyframe::GetPosition()const {
	DirectX::XMFLOAT3 position;
	DirectX::XMStoreFloat3(&position, this->PositionAndFOV);
	return position;
}

DirectX::XMFLOAT4 tks::Math::CameraKeyframe::GetRotationQuat() const {
	DirectX::XMFLOAT4 Quat;
	DirectX::XMStoreFloat4(&Quat, this->RotationQuat);
	return Quat;
}

float tks::Math::CameraKeyframe::GetFOV() const {
	return DirectX::XMVectorGetW(this->PositionAndFOV);
}

DirectX::XMFLOAT3 tks::Math::CameraKeyframe::GetRotationEuler()const {
	DirectX::XMFLOAT3 Euler;
	CSQuatToEuler(this->GetRotationQuat(), Euler);
	return Euler;
}

DirectX::XMFLOAT4 tks::Math::CameraKeyframe::GetPositionAndFOV()const {
	DirectX::XMFLOAT4 PositionAndFOV;
	DirectX::XMStoreFloat4(&PositionAndFOV, this->PositionAndFOV);
	return PositionAndFOV;
}

tks::Math::DOFParam tks::Math::CameraKeyframe::GetDOF()const {
    DirectX::XMFLOAT4 dof;
    DirectX::XMStoreFloat4(&dof, this->dof);
    return { dof.x,dof.y,dof.z,dof.w };
}

DirectX::XMVECTOR tks::Math::View::ToPositionAndFOV() {
    return DirectX::XMVectorSet(
        this->position.x,
        this->position.y,
        this->position.z,
        this->FOV
    );
}
DirectX::XMVECTOR tks::Math::View::ToRotationQuat() {
    return tks::Math::CSEulerToQuatVec(this->rotation);
}
DirectX::XMVECTOR tks::Math::View::ToDOFPack() {
    return DirectX::XMVectorSet(
        this->dof.NearBlurry,
        this->dof.NearCrisp,
        this->dof.FarCrisp,
        this->dof.FarBlurry
    );
}