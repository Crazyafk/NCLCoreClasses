#include "Camera.h"
#include "Controller.h"

using namespace NCL;

/*
Polls the camera for keyboard / mouse movement.
Should be done once per frame! Pass it the msec since
last frame (default value is for simplicities sake...)
*/
void Camera::UpdateCamera(float dt) {
	if (!activeController) return;

	if (controllerDoPitch) {
		pitch -= activeController->GetNamedAxis("YLook");
		pitch = std::clamp(-90.0f, pitch, 90.0f); //Bounds check the pitch, to be between straight up and straight down ;)
	}
	
	if (controllerDoYaw) {
		yaw -= activeController->GetNamedAxis("XLook");
		if (yaw < 0) {
			yaw += 360.0f;
		}
		if (yaw > 360.0f) {
			yaw -= 360.0f;
		}
	}

	if (!controllerDoPosition) return;

	float frameSpeed = speed * dt;

	MoveYawRelative( Vector3(
		activeController->GetNamedAxis("Sidestep"), 
		0, 
		-activeController->GetNamedAxis("Forward"))
		* frameSpeed);

	position.y += activeController->GetNamedAxis("UpDown") * frameSpeed;
}

void Camera::MoveYawRelative(Vector3 v, bool moveYWithPitch) {
	Matrix3 yawRotation = Matrix::Rotation(yaw, Vector3(0, 1, 0));
	Vector3 movement = yawRotation * v;

	if (moveYWithPitch) {
		float horTravelled = Maths::Vector::Length(Vector2(movement.x, movement.z));
		float ratio = tan(Maths::DegreesToRadians(pitch));
		float up = -(ratio * horTravelled);	// Get O from O/A. no idea why it needs to be made negative
		movement += Vector3(0, up, 0);
	}

	position += movement;
}

/*
Generates a view matrix for the camera's viewpoint. This matrix can be sent
straight to the shader...it's already an 'inverse camera' matrix.
*/
Matrix4 Camera::BuildViewMatrix() const {
	//Why do a complicated matrix inversion, when we can just generate the matrix
	//using the negative values ;). The matrix multiplication order is important!
	return	Matrix::Rotation(-pitch, Vector3(1, 0, 0)) *
		Matrix::Rotation(-yaw, Vector3(0, 1, 0)) *
		Matrix::Translation(-position);
};

Camera& Camera::LookTowards(Vector3 target) {
	Vector3 diff = position - target;
	yaw = Maths::RadiansToDegrees(atan2(diff.x, diff.z));
	
	float xzDiff = Maths::Vector::Length(Vector2(diff.x, diff.z));
	pitch = Maths::RadiansToDegrees(atan2(diff.y, xzDiff));
	if (target.y < position.y) pitch = -pitch;

	return *this;
}

// Alternative to LookTowards(), that sets camera position based on its rotation, not the other way round.
Camera& Camera::PositionToLookTowards(Vector3 target, float distance) {
	float y = sin(Maths::DegreesToRadians(pitch)) * distance;
	float h = cos(Maths::DegreesToRadians(pitch)) * distance;

	float x = sin(Maths::DegreesToRadians(yaw)) * h;
	float z = cos(Maths::DegreesToRadians(yaw)) * h;

	x = abs(x);
	y = abs(y);
	z = abs(z);
	if (180 < yaw && yaw < 360) x = -x;		// Looking in +X direction
	if (pitch > 0) y = -y;					// Looking up (+Y)
	if (90 < yaw && yaw < 270) z = -z;		// Looking in +Z direction

	Vector3 offset = Vector3(x, y, z);
	SetPosition(target + offset);

	return *this;
}

Matrix4 PerspectiveCamera::BuildProjectionMatrix(float currentAspect) const {
	return Matrix::Perspective(nearPlane, farPlane, currentAspect, fov);
}

Matrix4 OrhographicCamera::BuildProjectionMatrix(float currentAspect) const {
	return Matrix::Orthographic(left, right, bottom, top, nearPlane, farPlane);
}