import * as $protobuf from "protobufjs";
import Long = require("long");
/** Namespace agent. */
export namespace agent {

    /** Namespace transport. */
    namespace transport {

        /** Properties of a RemoteIngestEnvelope. */
        interface IRemoteIngestEnvelope {

            /** RemoteIngestEnvelope agentInstanceId */
            agentInstanceId?: (string|null);

            /** RemoteIngestEnvelope fileSystemEvent */
            fileSystemEvent?: (FileSystemHook.IFileSystemHookProtocol|null);

            /** RemoteIngestEnvelope processExecutableName */
            processExecutableName?: (string|null);
        }

        /** Represents a RemoteIngestEnvelope. */
        class RemoteIngestEnvelope implements IRemoteIngestEnvelope {

            /**
             * Constructs a new RemoteIngestEnvelope.
             * @param [properties] Properties to set
             */
            constructor(properties?: agent.transport.IRemoteIngestEnvelope);

            /** RemoteIngestEnvelope agentInstanceId. */
            public agentInstanceId: string;

            /** RemoteIngestEnvelope fileSystemEvent. */
            public fileSystemEvent?: (FileSystemHook.IFileSystemHookProtocol|null);

            /** RemoteIngestEnvelope processExecutableName. */
            public processExecutableName: string;

            /**
             * Creates a new RemoteIngestEnvelope instance using the specified properties.
             * @param [properties] Properties to set
             * @returns RemoteIngestEnvelope instance
             */
            public static create(properties?: agent.transport.IRemoteIngestEnvelope): agent.transport.RemoteIngestEnvelope;

            /**
             * Encodes the specified RemoteIngestEnvelope message. Does not implicitly {@link agent.transport.RemoteIngestEnvelope.verify|verify} messages.
             * @param message RemoteIngestEnvelope message or plain object to encode
             * @param [writer] Writer to encode to
             * @returns Writer
             */
            public static encode(message: agent.transport.IRemoteIngestEnvelope, writer?: $protobuf.Writer): $protobuf.Writer;

            /**
             * Encodes the specified RemoteIngestEnvelope message, length delimited. Does not implicitly {@link agent.transport.RemoteIngestEnvelope.verify|verify} messages.
             * @param message RemoteIngestEnvelope message or plain object to encode
             * @param [writer] Writer to encode to
             * @returns Writer
             */
            public static encodeDelimited(message: agent.transport.IRemoteIngestEnvelope, writer?: $protobuf.Writer): $protobuf.Writer;

            /**
             * Decodes a RemoteIngestEnvelope message from the specified reader or buffer.
             * @param reader Reader or buffer to decode from
             * @param [length] Message length if known beforehand
             * @returns RemoteIngestEnvelope
             * @throws {Error} If the payload is not a reader or valid buffer
             * @throws {$protobuf.util.ProtocolError} If required fields are missing
             */
            public static decode(reader: ($protobuf.Reader|Uint8Array), length?: number): agent.transport.RemoteIngestEnvelope;

            /**
             * Decodes a RemoteIngestEnvelope message from the specified reader or buffer, length delimited.
             * @param reader Reader or buffer to decode from
             * @returns RemoteIngestEnvelope
             * @throws {Error} If the payload is not a reader or valid buffer
             * @throws {$protobuf.util.ProtocolError} If required fields are missing
             */
            public static decodeDelimited(reader: ($protobuf.Reader|Uint8Array)): agent.transport.RemoteIngestEnvelope;

            /**
             * Verifies a RemoteIngestEnvelope message.
             * @param message Plain object to verify
             * @returns `null` if valid, otherwise the reason why it is not
             */
            public static verify(message: { [k: string]: any }): (string|null);

            /**
             * Creates a RemoteIngestEnvelope message from a plain object. Also converts values to their respective internal types.
             * @param object Plain object
             * @returns RemoteIngestEnvelope
             */
            public static fromObject(object: { [k: string]: any }): agent.transport.RemoteIngestEnvelope;

            /**
             * Creates a plain object from a RemoteIngestEnvelope message. Also converts values to other types if specified.
             * @param message RemoteIngestEnvelope
             * @param [options] Conversion options
             * @returns Plain object
             */
            public static toObject(message: agent.transport.RemoteIngestEnvelope, options?: $protobuf.IConversionOptions): { [k: string]: any };

            /**
             * Converts this RemoteIngestEnvelope to JSON.
             * @returns JSON object
             */
            public toJSON(): { [k: string]: any };

            /**
             * Gets the default type url for RemoteIngestEnvelope
             * @param [typeUrlPrefix] your custom typeUrlPrefix(default "type.googleapis.com")
             * @returns The default type url
             */
            public static getTypeUrl(typeUrlPrefix?: string): string;
        }
    }
}

/** Namespace FileSystemHook. */
export namespace FileSystemHook {

    /** Properties of a ProcessInfo. */
    interface IProcessInfo {

        /** ProcessInfo pid */
        pid?: (number|null);

        /** ProcessInfo path */
        path?: (string|null);

        /** ProcessInfo architecture */
        architecture?: (number|null);
    }

    /** Represents a ProcessInfo. */
    class ProcessInfo implements IProcessInfo {

        /**
         * Constructs a new ProcessInfo.
         * @param [properties] Properties to set
         */
        constructor(properties?: FileSystemHook.IProcessInfo);

        /** ProcessInfo pid. */
        public pid: number;

        /** ProcessInfo path. */
        public path: string;

        /** ProcessInfo architecture. */
        public architecture: number;

        /**
         * Creates a new ProcessInfo instance using the specified properties.
         * @param [properties] Properties to set
         * @returns ProcessInfo instance
         */
        public static create(properties?: FileSystemHook.IProcessInfo): FileSystemHook.ProcessInfo;

        /**
         * Encodes the specified ProcessInfo message. Does not implicitly {@link FileSystemHook.ProcessInfo.verify|verify} messages.
         * @param message ProcessInfo message or plain object to encode
         * @param [writer] Writer to encode to
         * @returns Writer
         */
        public static encode(message: FileSystemHook.IProcessInfo, writer?: $protobuf.Writer): $protobuf.Writer;

        /**
         * Encodes the specified ProcessInfo message, length delimited. Does not implicitly {@link FileSystemHook.ProcessInfo.verify|verify} messages.
         * @param message ProcessInfo message or plain object to encode
         * @param [writer] Writer to encode to
         * @returns Writer
         */
        public static encodeDelimited(message: FileSystemHook.IProcessInfo, writer?: $protobuf.Writer): $protobuf.Writer;

        /**
         * Decodes a ProcessInfo message from the specified reader or buffer.
         * @param reader Reader or buffer to decode from
         * @param [length] Message length if known beforehand
         * @returns ProcessInfo
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        public static decode(reader: ($protobuf.Reader|Uint8Array), length?: number): FileSystemHook.ProcessInfo;

        /**
         * Decodes a ProcessInfo message from the specified reader or buffer, length delimited.
         * @param reader Reader or buffer to decode from
         * @returns ProcessInfo
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        public static decodeDelimited(reader: ($protobuf.Reader|Uint8Array)): FileSystemHook.ProcessInfo;

        /**
         * Verifies a ProcessInfo message.
         * @param message Plain object to verify
         * @returns `null` if valid, otherwise the reason why it is not
         */
        public static verify(message: { [k: string]: any }): (string|null);

        /**
         * Creates a ProcessInfo message from a plain object. Also converts values to their respective internal types.
         * @param object Plain object
         * @returns ProcessInfo
         */
        public static fromObject(object: { [k: string]: any }): FileSystemHook.ProcessInfo;

        /**
         * Creates a plain object from a ProcessInfo message. Also converts values to other types if specified.
         * @param message ProcessInfo
         * @param [options] Conversion options
         * @returns Plain object
         */
        public static toObject(message: FileSystemHook.ProcessInfo, options?: $protobuf.IConversionOptions): { [k: string]: any };

        /**
         * Converts this ProcessInfo to JSON.
         * @returns JSON object
         */
        public toJSON(): { [k: string]: any };

        /**
         * Gets the default type url for ProcessInfo
         * @param [typeUrlPrefix] your custom typeUrlPrefix(default "type.googleapis.com")
         * @returns The default type url
         */
        public static getTypeUrl(typeUrlPrefix?: string): string;
    }

    /** Properties of a FileSystemHookProtocol. */
    interface IFileSystemHookProtocol {

        /** FileSystemHookProtocol processInfo */
        processInfo?: (FileSystemHook.IProcessInfo|null);

        /** FileSystemHookProtocol filePath */
        filePath?: (string|null);

        /** FileSystemHookProtocol operationType */
        operationType?: (number|null);

        /** FileSystemHookProtocol desiredAccess */
        desiredAccess?: (number|null);

        /** FileSystemHookProtocol shareMode */
        shareMode?: (number|null);

        /** FileSystemHookProtocol creationDisposition */
        creationDisposition?: (number|null);

        /** FileSystemHookProtocol flagsAndAttributes */
        flagsAndAttributes?: (number|null);

        /** FileSystemHookProtocol bytesToWrite */
        bytesToWrite?: (number|null);

        /** FileSystemHookProtocol fileOffset */
        fileOffset?: (number|Long|null);
    }

    /** Represents a FileSystemHookProtocol. */
    class FileSystemHookProtocol implements IFileSystemHookProtocol {

        /**
         * Constructs a new FileSystemHookProtocol.
         * @param [properties] Properties to set
         */
        constructor(properties?: FileSystemHook.IFileSystemHookProtocol);

        /** FileSystemHookProtocol processInfo. */
        public processInfo?: (FileSystemHook.IProcessInfo|null);

        /** FileSystemHookProtocol filePath. */
        public filePath: string;

        /** FileSystemHookProtocol operationType. */
        public operationType: number;

        /** FileSystemHookProtocol desiredAccess. */
        public desiredAccess: number;

        /** FileSystemHookProtocol shareMode. */
        public shareMode: number;

        /** FileSystemHookProtocol creationDisposition. */
        public creationDisposition: number;

        /** FileSystemHookProtocol flagsAndAttributes. */
        public flagsAndAttributes: number;

        /** FileSystemHookProtocol bytesToWrite. */
        public bytesToWrite: number;

        /** FileSystemHookProtocol fileOffset. */
        public fileOffset: (number|Long);

        /**
         * Creates a new FileSystemHookProtocol instance using the specified properties.
         * @param [properties] Properties to set
         * @returns FileSystemHookProtocol instance
         */
        public static create(properties?: FileSystemHook.IFileSystemHookProtocol): FileSystemHook.FileSystemHookProtocol;

        /**
         * Encodes the specified FileSystemHookProtocol message. Does not implicitly {@link FileSystemHook.FileSystemHookProtocol.verify|verify} messages.
         * @param message FileSystemHookProtocol message or plain object to encode
         * @param [writer] Writer to encode to
         * @returns Writer
         */
        public static encode(message: FileSystemHook.IFileSystemHookProtocol, writer?: $protobuf.Writer): $protobuf.Writer;

        /**
         * Encodes the specified FileSystemHookProtocol message, length delimited. Does not implicitly {@link FileSystemHook.FileSystemHookProtocol.verify|verify} messages.
         * @param message FileSystemHookProtocol message or plain object to encode
         * @param [writer] Writer to encode to
         * @returns Writer
         */
        public static encodeDelimited(message: FileSystemHook.IFileSystemHookProtocol, writer?: $protobuf.Writer): $protobuf.Writer;

        /**
         * Decodes a FileSystemHookProtocol message from the specified reader or buffer.
         * @param reader Reader or buffer to decode from
         * @param [length] Message length if known beforehand
         * @returns FileSystemHookProtocol
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        public static decode(reader: ($protobuf.Reader|Uint8Array), length?: number): FileSystemHook.FileSystemHookProtocol;

        /**
         * Decodes a FileSystemHookProtocol message from the specified reader or buffer, length delimited.
         * @param reader Reader or buffer to decode from
         * @returns FileSystemHookProtocol
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        public static decodeDelimited(reader: ($protobuf.Reader|Uint8Array)): FileSystemHook.FileSystemHookProtocol;

        /**
         * Verifies a FileSystemHookProtocol message.
         * @param message Plain object to verify
         * @returns `null` if valid, otherwise the reason why it is not
         */
        public static verify(message: { [k: string]: any }): (string|null);

        /**
         * Creates a FileSystemHookProtocol message from a plain object. Also converts values to their respective internal types.
         * @param object Plain object
         * @returns FileSystemHookProtocol
         */
        public static fromObject(object: { [k: string]: any }): FileSystemHook.FileSystemHookProtocol;

        /**
         * Creates a plain object from a FileSystemHookProtocol message. Also converts values to other types if specified.
         * @param message FileSystemHookProtocol
         * @param [options] Conversion options
         * @returns Plain object
         */
        public static toObject(message: FileSystemHook.FileSystemHookProtocol, options?: $protobuf.IConversionOptions): { [k: string]: any };

        /**
         * Converts this FileSystemHookProtocol to JSON.
         * @returns JSON object
         */
        public toJSON(): { [k: string]: any };

        /**
         * Gets the default type url for FileSystemHookProtocol
         * @param [typeUrlPrefix] your custom typeUrlPrefix(default "type.googleapis.com")
         * @returns The default type url
         */
        public static getTypeUrl(typeUrlPrefix?: string): string;
    }
}
