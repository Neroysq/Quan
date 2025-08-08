using UnityEngine;
using UnityEngine.XR;
using UnityEngine.XR.Interaction.Toolkit;
using System.Collections;

namespace Quan.Combat
{
    public class HapticManager : MonoBehaviour
    {
        private static HapticManager instance;
        public static HapticManager Instance
        {
            get
            {
                if (instance == null)
                {
                    instance = FindObjectOfType<HapticManager>();
                    if (instance == null)
                    {
                        GameObject go = new GameObject("HapticManager");
                        instance = go.AddComponent<HapticManager>();
                    }
                }
                return instance;
            }
        }
        
        [Header("Haptic Patterns")]
        [SerializeField] private HapticPattern lightHit = new HapticPattern(0.3f, 0.1f);
        [SerializeField] private HapticPattern mediumHit = new HapticPattern(0.6f, 0.15f);
        [SerializeField] private HapticPattern heavyHit = new HapticPattern(1.0f, 0.2f);
        [SerializeField] private HapticPattern blocked = new HapticPattern(0.2f, 0.05f);
        [SerializeField] private HapticPattern critical = new HapticPattern(1.0f, 0.3f);
        
        private XRController leftController;
        private XRController rightController;
        
        [System.Serializable]
        public struct HapticPattern
        {
            public float amplitude;
            public float duration;
            
            public HapticPattern(float amp, float dur)
            {
                amplitude = amp;
                duration = dur;
            }
        }
        
        void Awake()
        {
            if (instance != null && instance != this)
            {
                Destroy(gameObject);
                return;
            }
            instance = this;
            DontDestroyOnLoad(gameObject);
        }
        
        void Start()
        {
            FindControllers();
        }
        
        void FindControllers()
        {
            XRController[] controllers = FindObjectsOfType<XRController>();
            foreach (var controller in controllers)
            {
                if (controller.controllerNode == XRNode.LeftHand)
                    leftController = controller;
                else if (controller.controllerNode == XRNode.RightHand)
                    rightController = controller;
            }
        }
        
        public void TriggerImpact(float intensity, XRNode hand)
        {
            HapticPattern pattern = GetPatternForIntensity(intensity);
            SendHaptic(pattern, hand);
        }
        
        public void TriggerPunchImpact(PunchData punchData)
        {
            float normalizedSpeed = Mathf.Clamp01(punchData.speed / 10f);
            HapticPattern pattern = GetPatternForIntensity(normalizedSpeed);
            
            if (punchData.type == PunchType.Uppercut || punchData.type == PunchType.Cross)
            {
                pattern.amplitude = Mathf.Min(pattern.amplitude * 1.2f, 1f);
            }
            
            SendHaptic(pattern, punchData.hand);
        }
        
        public void TriggerBlocked(XRNode hand)
        {
            SendHaptic(blocked, hand);
        }
        
        public void TriggerCritical(XRNode hand)
        {
            StartCoroutine(CriticalHapticSequence(hand));
        }
        
        IEnumerator CriticalHapticSequence(XRNode hand)
        {
            SendHaptic(new HapticPattern(1.0f, 0.1f), hand);
            yield return new WaitForSeconds(0.1f);
            SendHaptic(new HapticPattern(0.5f, 0.1f), hand);
            yield return new WaitForSeconds(0.1f);
            SendHaptic(new HapticPattern(0.3f, 0.1f), hand);
        }
        
        HapticPattern GetPatternForIntensity(float intensity)
        {
            if (intensity < 0.33f)
                return lightHit;
            else if (intensity < 0.66f)
                return mediumHit;
            else
                return heavyHit;
        }
        
        void SendHaptic(HapticPattern pattern, XRNode hand)
        {
            XRController controller = hand == XRNode.LeftHand ? leftController : rightController;
            
            if (controller != null)
            {
                controller.SendHapticImpulse(pattern.amplitude, pattern.duration);
            }
            else
            {
                InputDevice device = InputDevices.GetDeviceAtXRNode(hand);
                if (device.isValid)
                {
                    uint channel = 0;
                    device.SendHapticImpulse(channel, pattern.amplitude, pattern.duration);
                }
            }
        }
        
        public void TriggerComboHaptic(int comboCount, XRNode hand)
        {
            float amplitude = Mathf.Min(0.2f + (comboCount * 0.1f), 1.0f);
            float duration = 0.05f;
            
            for (int i = 0; i < Mathf.Min(comboCount, 3); i++)
            {
                StartCoroutine(DelayedHaptic(new HapticPattern(amplitude, duration), hand, i * 0.1f));
            }
        }
        
        IEnumerator DelayedHaptic(HapticPattern pattern, XRNode hand, float delay)
        {
            yield return new WaitForSeconds(delay);
            SendHaptic(pattern, hand);
        }
    }
}