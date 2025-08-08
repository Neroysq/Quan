using UnityEngine;
using UnityEngine.XR;
using UnityEngine.XR.Interaction.Toolkit;
using UnityEngine.Events;

namespace Quan.Combat
{
    [System.Serializable]
    public struct PunchData
    {
        public Vector3 velocity;
        public float speed;
        public Vector3 direction;
        public XRNode hand;
        public PunchType type;
        public Vector3 impactPoint;
        public float timestamp;
    }

    public enum PunchType
    {
        Jab,
        Cross,
        Hook,
        Uppercut,
        Unknown
    }

    public class PunchDetector : MonoBehaviour
    {
        [Header("Detection Settings")]
        [SerializeField] private float punchThreshold = 2.0f;
        [SerializeField] private float maxPunchSpeed = 10.0f;
        [SerializeField] private float velocitySampleRate = 90f;
        
        [Header("Hand Settings")]
        [SerializeField] private XRNode handNode;
        [SerializeField] private XRController controller;
        
        [Header("Collision")]
        [SerializeField] private float colliderRadius = 0.08f;
        [SerializeField] private LayerMask targetLayers;
        
        [Header("Events")]
        public UnityEvent<PunchData> OnPunchStart;
        public UnityEvent<PunchData> OnPunchConnect;
        public UnityEvent<float> OnVelocityUpdate;
        
        private Vector3 previousPosition;
        private Vector3 currentVelocity;
        private float currentSpeed;
        private bool isPunching = false;
        private float lastSampleTime;
        private SphereCollider fistCollider;
        
        private const float SAMPLE_INTERVAL = 0.011f; // ~90Hz
        
        void Start()
        {
            if (controller == null)
                controller = GetComponent<XRController>();
                
            SetupCollider();
            previousPosition = transform.position;
            lastSampleTime = Time.time;
        }
        
        void SetupCollider()
        {
            fistCollider = gameObject.AddComponent<SphereCollider>();
            fistCollider.radius = colliderRadius;
            fistCollider.isTrigger = true;
        }
        
        void Update()
        {
            if (Time.time - lastSampleTime >= SAMPLE_INTERVAL)
            {
                CalculateVelocity();
                DetectPunch();
                lastSampleTime = Time.time;
            }
        }
        
        void CalculateVelocity()
        {
            float deltaTime = Time.time - lastSampleTime;
            if (deltaTime > 0)
            {
                currentVelocity = (transform.position - previousPosition) / deltaTime;
                currentSpeed = currentVelocity.magnitude;
                previousPosition = transform.position;
                
                OnVelocityUpdate?.Invoke(currentSpeed);
            }
        }
        
        void DetectPunch()
        {
            if (currentSpeed >= punchThreshold && !isPunching)
            {
                StartPunch();
            }
            else if (currentSpeed < punchThreshold * 0.5f && isPunching)
            {
                EndPunch();
            }
        }
        
        void StartPunch()
        {
            isPunching = true;
            
            PunchData data = new PunchData
            {
                velocity = currentVelocity,
                speed = currentSpeed,
                direction = currentVelocity.normalized,
                hand = handNode,
                type = ClassifyPunch(),
                timestamp = Time.time
            };
            
            OnPunchStart?.Invoke(data);
        }
        
        void EndPunch()
        {
            isPunching = false;
        }
        
        PunchType ClassifyPunch()
        {
            Vector3 localVelocity = transform.InverseTransformDirection(currentVelocity);
            
            float forwardComponent = Mathf.Abs(localVelocity.z);
            float sidewaysComponent = Mathf.Abs(localVelocity.x);
            float upwardComponent = localVelocity.y;
            
            if (upwardComponent > forwardComponent * 0.7f)
                return PunchType.Uppercut;
            
            if (sidewaysComponent > forwardComponent * 1.2f)
                return PunchType.Hook;
            
            if (handNode == XRNode.LeftHand)
                return forwardComponent > sidewaysComponent ? PunchType.Jab : PunchType.Hook;
            else
                return forwardComponent > sidewaysComponent ? PunchType.Cross : PunchType.Hook;
        }
        
        void OnTriggerEnter(Collider other)
        {
            if (!isPunching) return;
            
            if (((1 << other.gameObject.layer) & targetLayers) != 0)
            {
                PunchData data = new PunchData
                {
                    velocity = currentVelocity,
                    speed = currentSpeed,
                    direction = currentVelocity.normalized,
                    hand = handNode,
                    type = ClassifyPunch(),
                    impactPoint = other.ClosestPoint(transform.position),
                    timestamp = Time.time
                };
                
                OnPunchConnect?.Invoke(data);
                
                TriggerHaptics(currentSpeed / maxPunchSpeed);
            }
        }
        
        void TriggerHaptics(float normalizedIntensity)
        {
            if (controller != null)
            {
                float amplitude = Mathf.Lerp(0.3f, 1.0f, normalizedIntensity);
                float duration = Mathf.Lerp(0.1f, 0.2f, normalizedIntensity);
                
                controller.SendHapticImpulse(amplitude, duration);
            }
        }
        
        public float GetCurrentSpeed() => currentSpeed;
        public bool IsPunching() => isPunching;
    }
}