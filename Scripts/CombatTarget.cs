using UnityEngine;
using System.Collections;

namespace Quan.Combat
{
    public class CombatTarget : MonoBehaviour
    {
        [Header("Health")]
        [SerializeField] private float maxHealth = 100f;
        [SerializeField] private float currentHealth;
        [SerializeField] private float respawnDelay = 2f;
        
        [Header("Damage Multipliers")]
        [SerializeField] private float headMultiplier = 1.5f;
        [SerializeField] private float bodyMultiplier = 1.0f;
        
        [Header("Visual Feedback")]
        [SerializeField] private Renderer targetRenderer;
        [SerializeField] private Color damageFlashColor = Color.red;
        [SerializeField] private float flashDuration = 0.1f;
        [SerializeField] private AnimationCurve knockbackCurve;
        
        [Header("Damage Numbers")]
        [SerializeField] private GameObject damageNumberPrefab;
        [SerializeField] private Transform damageNumberSpawnPoint;
        [SerializeField] private float damageNumberLifetime = 1f;
        
        [Header("Audio")]
        [SerializeField] private AudioSource audioSource;
        [SerializeField] private AudioClip[] hitSounds;
        [SerializeField] private float pitchVariation = 0.2f;
        
        private Color originalColor;
        private Vector3 originalPosition;
        private Coroutine flashCoroutine;
        private bool isDead = false;
        
        void Start()
        {
            currentHealth = maxHealth;
            originalPosition = transform.position;
            
            if (targetRenderer != null)
                originalColor = targetRenderer.material.color;
                
            if (audioSource == null)
                audioSource = GetComponent<AudioSource>();
        }
        
        public void OnPunchHit(PunchData punchData)
        {
            if (isDead) return;
            
            float damage = CalculateDamage(punchData);
            ApplyDamage(damage);
            
            ShowDamageNumber(damage, punchData.impactPoint);
            PlayHitSound(punchData.speed);
            ApplyKnockback(punchData.direction, punchData.speed);
            
            if (flashCoroutine != null)
                StopCoroutine(flashCoroutine);
            flashCoroutine = StartCoroutine(DamageFlash());
        }
        
        float CalculateDamage(PunchData punchData)
        {
            float baseDamage = Mathf.Lerp(5f, 20f, punchData.speed / 10f);
            
            float multiplier = bodyMultiplier;
            if (punchData.impactPoint.y > transform.position.y + 0.5f)
                multiplier = headMultiplier;
            
            float typeDamageBonus = punchData.type switch
            {
                PunchType.Cross => 1.2f,
                PunchType.Uppercut => 1.3f,
                PunchType.Hook => 1.1f,
                _ => 1.0f
            };
            
            return baseDamage * multiplier * typeDamageBonus;
        }
        
        void ApplyDamage(float damage)
        {
            currentHealth -= damage;
            currentHealth = Mathf.Clamp(currentHealth, 0, maxHealth);
            
            if (currentHealth <= 0 && !isDead)
            {
                Die();
            }
        }
        
        void ShowDamageNumber(float damage, Vector3 position)
        {
            if (damageNumberPrefab == null) return;
            
            GameObject damageNumber = Instantiate(damageNumberPrefab, position, Quaternion.identity);
            
            if (damageNumber.TryGetComponent<TextMesh>(out TextMesh textMesh))
            {
                textMesh.text = Mathf.RoundToInt(damage).ToString();
                
                if (damage > 15f)
                {
                    textMesh.color = Color.yellow;
                    textMesh.fontSize = 24;
                }
            }
            
            StartCoroutine(AnimateDamageNumber(damageNumber));
        }
        
        IEnumerator AnimateDamageNumber(GameObject damageNumber)
        {
            float elapsed = 0;
            Vector3 startPos = damageNumber.transform.position;
            
            while (elapsed < damageNumberLifetime)
            {
                elapsed += Time.deltaTime;
                float t = elapsed / damageNumberLifetime;
                
                damageNumber.transform.position = startPos + Vector3.up * (t * 0.5f);
                
                if (damageNumber.TryGetComponent<TextMesh>(out TextMesh text))
                {
                    Color color = text.color;
                    color.a = 1f - t;
                    text.color = color;
                }
                
                yield return null;
            }
            
            Destroy(damageNumber);
        }
        
        void PlayHitSound(float punchSpeed)
        {
            if (audioSource == null || hitSounds.Length == 0) return;
            
            AudioClip clip = hitSounds[Random.Range(0, hitSounds.Length)];
            float pitch = 1f + (punchSpeed / 10f - 0.5f) * pitchVariation;
            pitch = Mathf.Clamp(pitch, 0.8f, 1.3f);
            
            audioSource.pitch = pitch;
            audioSource.PlayOneShot(clip);
        }
        
        void ApplyKnockback(Vector3 direction, float force)
        {
            StartCoroutine(KnockbackAnimation(direction * force * 0.05f));
        }
        
        IEnumerator KnockbackAnimation(Vector3 knockback)
        {
            float duration = 0.3f;
            float elapsed = 0;
            Vector3 startPos = transform.position;
            
            while (elapsed < duration)
            {
                elapsed += Time.deltaTime;
                float t = elapsed / duration;
                float curveValue = knockbackCurve.Evaluate(t);
                
                transform.position = startPos + knockback * curveValue;
                yield return null;
            }
            
            transform.position = originalPosition;
        }
        
        IEnumerator DamageFlash()
        {
            if (targetRenderer != null)
            {
                targetRenderer.material.color = damageFlashColor;
                yield return new WaitForSeconds(flashDuration);
                targetRenderer.material.color = originalColor;
            }
        }
        
        void Die()
        {
            isDead = true;
            StartCoroutine(DeathSequence());
        }
        
        IEnumerator DeathSequence()
        {
            if (targetRenderer != null)
                targetRenderer.material.color = Color.black;
            
            yield return new WaitForSeconds(respawnDelay);
            
            Respawn();
        }
        
        void Respawn()
        {
            isDead = false;
            currentHealth = maxHealth;
            transform.position = originalPosition;
            
            if (targetRenderer != null)
                targetRenderer.material.color = originalColor;
        }
        
        public float GetHealthPercentage() => currentHealth / maxHealth;
    }
}