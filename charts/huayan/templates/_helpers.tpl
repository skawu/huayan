{{- /*
Huayan Helm chart template helpers.

Usage in templates:
  {{ include "huayan.name" . }}
  {{ include "huayan.labels" . }}
  {{ include "huayan.selectorLabels" . }}
*/}}

{{- /*
huayan.name
Expand the chart name (truncated to 63 chars).
*/}}
{{- define "huayan.name" -}}
{{- default .Chart.Name .Values.nameOverride | trunc 63 | trimSuffix "-" }}
{{- end }}

{{- /*
huayan.fullname
Create a default fully qualified app name (truncated to 63 chars).
Uses .Release.Name if fullnameOverride is not set.
*/}}
{{- define "huayan.fullname" -}}
{{- if .Values.fullnameOverride }}
{{- .Values.fullnameOverride | trunc 63 | trimSuffix "-" }}
{{- else }}
{{- $name := default .Chart.Name .Values.nameOverride }}
{{- if contains $name .Release.Name }}
{{- .Release.Name | trunc 63 | trimSuffix "-" }}
{{- else }}
{{- printf "%s-%s" .Release.Name $name | trunc 63 | trimSuffix "-" }}
{{- end }}
{{- end }}
{{- end }}

{{- /*
huayan.chart
Chart name + version.
*/}}
{{- define "huayan.chart" -}}
{{- printf "%s-%s" .Chart.Name .Chart.Version | replace "+" "_" | trunc 63 | trimSuffix "-" }}
{{- end }}

{{- /*
huayan.labels
Standard Kubernetes labels used by all resources.
*/}}
{{- define "huayan.labels" -}}
helm.sh/chart: {{ include "huayan.chart" . }}
{{ include "huayan.selectorLabels" . }}
{{- if .Chart.AppVersion }}
app.kubernetes.io/version: {{ .Chart.AppVersion | quote }}
{{- end }}
app.kubernetes.io/managed-by: {{ .Release.Service }}
{{- end }}

{{- /*
huayan.selectorLabels
Selector labels used by Deployments and Services.
*/}}
{{- define "huayan.selectorLabels" -}}
app.kubernetes.io/name: {{ include "huayan.name" . }}
app.kubernetes.io/instance: {{ .Release.Name }}
{{- end }}

{{- /*
huayan.componentLabels
Labels for a specific component (service within the chart).
Usage: {{ include "huayan.componentLabels" (dict "component" "mosquitto" "ctx" $) }}
*/}}
{{- define "huayan.componentLabels" -}}
app.kubernetes.io/name: {{ include "huayan.name" .ctx }}
app.kubernetes.io/instance: {{ .ctx.Release.Name }}
app.kubernetes.io/component: {{ .component }}
app.kubernetes.io/version: {{ .ctx.Chart.AppVersion | quote }}
app.kubernetes.io/managed-by: {{ .ctx.Release.Service }}
{{- end }}

{{- /*
huayan.componentSelectorLabels
Selector labels for a specific component.
Usage: {{ include "huayan.componentSelectorLabels" (dict "component" "mosquitto" "ctx" $) }}
*/}}
{{- define "huayan.componentSelectorLabels" -}}
app.kubernetes.io/name: {{ include "huayan.name" .ctx }}
app.kubernetes.io/instance: {{ .ctx.Release.Name }}
app.kubernetes.io/component: {{ .component }}
{{- end }}

{{- /*
huayan.serviceAccountName
Return the service account name to use (empty by default — uses default SA).
*/}}
{{- define "huayan.serviceAccountName" -}}
{{- if .Values.serviceAccount.create }}
{{- default (include "huayan.fullname" .) .Values.serviceAccount.name }}
{{- else }}
{{- default "default" .Values.serviceAccount.name }}
{{- end }}
{{- end }}

{{- /*
huayan.image
Return the full image reference for a component.
Supports both pre-built image mode and build-override mode.
Usage: {{ include "huayan.image" (dict "ctx" $ "component" "mosquitto") }}
*/}}
{{- define "huayan.image" -}}
{{- $comp := index .ctx.Values .component -}}
{{- if $comp.image.build.enabled -}}
{{- printf "%s:%s" $comp.image.build.localTag (default "latest" $comp.image.tag) -}}
{{- else -}}
{{- $registry := $comp.image.registry | default "docker.io" -}}
{{- $repo := $comp.image.repository -}}
{{- $tag := $comp.image.tag | default .ctx.Chart.AppVersion -}}
{{- $digest := $comp.image.digest -}}
{{- if $digest -}}
{{- printf "%s/%s@%s" $registry $repo $digest -}}
{{- else -}}
{{- printf "%s/%s:%s" $registry $repo $tag -}}
{{- end -}}
{{- end -}}
{{- end -}}

{{- /*
huayan.imagePullPolicy
Return the image pull policy for a component.
*/}}
{{- define "huayan.imagePullPolicy" -}}
{{- $comp := index .ctx.Values .component -}}
{{- if $comp.image.build.enabled -}}
{{- "Never" -}}
{{- else -}}
{{- $comp.image.pullPolicy | default "IfNotPresent" -}}
{{- end -}}
{{- end -}}

{{- /* vim: set filetype=helm: */}}
